#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
patch_crc.py - post-build image patcher for the S32K144_QSAR flashing stack.

Parses a Motorola S19 / Intel HEX firmware image (standard record layout as
emitted by arm-none-eabi-objcopy), computes the CRC-32 (reflected, poly
0xEDB88320 - identical to Common/Crc32.c and python zlib.crc32) over a
declared byte range, writes the result back into the image in place, then
RE-READS the patched file to verify the value landed. Both output formats
(.s19 and .hex) are patched so the Boot reads consistent values no matter
which file the tester downloads.

Modes (mirror Common/AppImageInfo.h / Common/AppSlots.h /
Common/FlashDriverInfo.h - update the constants together):

  app --slot a|b <s19> <hex>
      One A/B slot image: over [slotBase, slotInfoAddr) patches the whole
      image CRC-32 into the AppImageInfo block at the slot tail, plus the
      slot's info address (imageEnd), the git HEAD commit epoch (buildTime,
      uint32 seconds) and finally metaCrc = CRC-32 over the block's first
      20 bytes (protecting the block itself). Refuses to run on an image
      that does not carry the link-time sentinels ("PATC"/"1END"/"TIME" and
      version 2) - a silently skipped or double-applied patch would ship an
      image the Boot refuses at startup.

  driver <bin> <s19> <hex>
      RAM flash driver image (linked at 0x1FFF8800): CRC-32 over the image
      content behind the 32-byte header patched into the crc32 field, and
      the content extent patched into the imageSize field. The CRC is taken
      from the .bin (contiguous, gap-free); the tester MUST download the
      .bin via 0x34/0x36/0x37 so the RAM content matches it byte-exact -
      the .s19/.hex are patched too for debug tooling but may carry address
      gaps that do not exist in RAM.

  selftest
      builds synthetic slot-A/slot-B images, patches them, verifies every
      patched field (imageEnd / crc32 / buildTime / metaCrc) - no firmware
      artifacts needed.

Exits non-zero if anything did not land (a silently skipped patch would
ship an image the Boot refuses at startup).

Pure standard library, no pip dependencies.
"""

import os
import sys
import subprocess
import zlib
import struct

# ---- slot geometry + AppImageInfo v2 contract (Common/AppSlots.h,
# ---- Common/AppImageInfo.h) - THE shared constants with the C code
APP_IMAGE_MAGIC = 0x4D495041          # "APIM", little-endian word
APP_IMAGE_VERSION = 0x0002

APP_SLOTS = {
    'a': {'base': 0x00010000, 'end': 0x00046000, 'info': 0x00045FE0},
    'b': {'base': 0x00046000, 'end': 0x0007C000, 'info': 0x0007BFE0},
}

APP_INFO_OFF_IMAGEEND = 0x08          # field offsets inside the 32-byte block
APP_INFO_OFF_CRC = 0x0C
APP_INFO_OFF_BUILDTIME = 0x10
APP_INFO_OFF_METACRC = 0x14
APP_META_CRC_LEN = 0x14               # metaCrc input: magic..buildTime

# link-time sentinels (Common/AppImageInfo.h): the C initializer must carry
# exactly these - patch_crc refuses anything else (drift or double patch)
APP_SENTINEL_CRC = 0x50415443         # "PATC"
APP_SENTINEL_END = 0x444E4531         # "1END"
APP_SENTINEL_TIME = 0x454D4954        # "TIME"

FLASH_DRIVER_BASE = 0x1FFF8800       # Common/FlashDriverInfo.h
FLASH_DRIVER_INFO_SIZE = 0x20        # fixed-layout header extent
FLASH_DRIVER_CRC_OFF = 0x0C          # crc32 field inside the header
FLASH_DRIVER_SIZE_OFF = 0x10         # imageSize field inside the header


class PatchError(Exception):
    pass


def git_head_epoch():
    """Build timestamp contract: git HEAD commit epoch in seconds - identical
    for local builds and CI (both run inside a checkout, no clock involved).
    Repo root = two levels above this script (cmake/scripts/patch_crc.py)."""
    repo = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    try:
        out = subprocess.check_output(
            ['git', '-C', repo, 'log', '-1', '--format=%ct'],
            stderr=subprocess.STDOUT)
        return int(out.strip())
    except (OSError, subprocess.CalledProcessError, ValueError):
        raise PatchError('cannot read git HEAD epoch in %s - buildTime must '
                         'come from the commit, not the wall clock' % repo)


class SparseImage:
    """byte-addressed sparse memory built from the records of one file.
    Reads of unloaded bytes return 0xFF: the Boot CRCs the memory-mapped
    flash, where the linker-uncovered bytes read back as erased."""

    def __init__(self):
        self.data = {}
        self.min_addr = None
        self.max_addr = None    # exclusive

    def put(self, addr, chunk):
        for i, b in enumerate(chunk):
            self.data[addr + i] = b
        lo = addr
        hi = addr + len(chunk)
        self.min_addr = lo if self.min_addr is None else min(self.min_addr, lo)
        self.max_addr = hi if self.max_addr is None else max(self.max_addr, hi)

    def get(self, addr, length):
        return bytes(self.data.get(addr + i, 0xFF) for i in range(length))

    def max_used(self):
        return self.max_addr if self.max_addr is not None else 0


def _srec_parts(line):
    """'S1/S2/S3' -> (kind, count, raw bytes: addr+data+chk). None for
    header/termination records (S0/S7/S8/S9)."""
    if len(line) < 4 or line[0] != 'S':
        return None
    kind = line[1]
    if kind not in '123':
        return None
    count = int(line[2:4], 16)
    raw = bytes.fromhex(line[4:4 + count * 2])   # count bytes: addr+data+chk
    if len(raw) != count:
        raise PatchError('S%s record byte count mismatch' % kind)
    chk = raw[-1]
    # the S-record checksum covers count + address + data (one's complement)
    calc = (~(count + sum(raw[:-1]))) & 0xFF
    if chk != calc:
        raise PatchError('S%s record checksum mismatch' % kind)
    return kind, count, raw


def parse_s19(text):
    """Standard S-records: S1 = 2-byte address, S2 = 3-byte, S3 = 4-byte
    (address width = record number + 1). payload layout:
    [addr(N), data(count-N-1), checksum(1)]."""
    img = SparseImage()
    for line in text.splitlines():
        parts = _srec_parts(line.strip())
        if parts is None:
            continue
        kind, count, raw = parts
        addr_width = int(kind) + 1
        addr = int.from_bytes(raw[:addr_width], 'big')
        img.put(addr, raw[addr_width:count - 1])
    return img


def write_s19(text, addr, chunk):
    """patch `chunk` at `addr`, re-emit touched records with correct
    checksums (checksum covers count + address + data)."""
    out = []
    for line in text.splitlines():
        stripped = line.strip()
        parts = _srec_parts(stripped)
        if parts is None:
            out.append(line)
            continue
        kind, count, raw = parts
        raw = bytearray(raw)                 # mutable copy for patching
        aw = int(kind) + 1                   # address width in bytes
        rec_addr = int.from_bytes(raw[:aw], 'big')
        data_len = count - aw - 1
        lo = max(rec_addr, addr)
        hi = min(rec_addr + data_len, addr + len(chunk))
        if lo < hi:
            for i in range(lo, hi):
                raw[aw + (i - rec_addr)] = chunk[i - addr]
            raw[count - 1] = (~(count + sum(raw[:count - 1]))) & 0xFF
            out.append('S' + kind + '%02X' % count + raw.hex().upper())
        else:
            out.append(line)
    return '\n'.join(out) + '\n'


def parse_ihex(text):
    img = SparseImage()
    base = 0
    for line in text.splitlines():
        line = line.strip()
        if not line.startswith(':'):
            continue
        count = int(line[1:3], 16)
        addr = int(line[3:7], 16)
        rtype = int(line[7:9], 16)
        payload = bytes.fromhex(line[9:9 + count * 2])
        if rtype == 0x00:
            img.put(base + addr, payload)
        elif rtype == 0x02:          # extended segment address: base = val*16
            base = int.from_bytes(payload, 'big') << 4
        elif rtype == 0x04:          # extended linear address: base = val*64K
            base = int.from_bytes(payload, 'big') << 16
        elif rtype == 0x01:
            break
    return img


def write_ihex(text, addr, chunk):
    """patch `chunk` at `addr`, recompute the touched records' checksum
    (two's complement of count + address + type + data). Records carry a
    16-bit offset; the full address needs the running base from the
    extended-address records (type 02: segment*16, type 04: linear*64K)."""
    out = []
    base = 0
    for line in text.splitlines():
        stripped = line.strip()
        if not stripped.startswith(':') or len(stripped) < 11:
            out.append(line)
            continue
        count = int(stripped[1:3], 16)
        rec_addr = int(stripped[3:7], 16)
        rtype = int(stripped[7:9], 16)
        payload = bytes.fromhex(stripped[9:9 + count * 2])
        if rtype == 0x02:
            base = int.from_bytes(payload, 'big') << 4
            out.append(line)
            continue
        if rtype == 0x04:
            base = int.from_bytes(payload, 'big') << 16
            out.append(line)
            continue
        if rtype != 0x00:
            out.append(line)
            continue
        full = base + rec_addr
        if full <= addr + len(chunk) and addr < full + count:
            lo = max(full, addr)
            hi = min(full + count, addr + len(chunk))
            raw = bytearray(payload)
            for i in range(lo, hi):
                raw[i - full] = chunk[i - addr]
            chk = (-(count + (rec_addr >> 8) + (rec_addr & 0xFF) + rtype + sum(raw))) & 0xFF
            line = ':' + '%02X' % count + '%04X' % rec_addr + '%02X' % rtype + raw.hex().upper() + '%02X' % chk
        out.append(line)
    return '\n'.join(out) + '\n'


def _load(filenames):
    imgs = []
    for fn in filenames:
        with open(fn, 'r') as f:
            text = f.read()
        if text.lstrip().startswith(':'):
            imgs.append((parse_ihex(text), text))
        else:
            imgs.append((parse_s19(text), text))
    return imgs


def patch_app_slot(app_s19, app_hex, slot, build_time):
    """Slot image (A/B): CRC over [slotBase, slotInfoAddr) + the slot's info
    address (imageEnd) + buildTime patched into the AppImageInfo block at
    the slot tail, metaCrc (CRC over the block's first 20 bytes) written
    LAST so it covers the other patched fields. Verifies the sentinels
    BEFORE patching (drift / double-patch detector) and re-reads everything
    afterwards. All fields little-endian: the Boot reads them as native
    Cortex-M uint32."""
    cfg = APP_SLOTS[slot]
    base, info_addr = cfg['base'], cfg['info']
    (img_s19, text_s19), (img_hex, text_hex) = _load([app_s19, app_hex])

    # sentinel gate: magic + version + the three patch sentinels must read
    # back exactly what image_info.c linked (any drift = wrong artifact or
    # an already-patched file - never patch twice)
    for fmt, img in (('s19', img_s19), ('hex', img_hex)):
        magic, version, end, crc, btime = struct.unpack(
            '<5I', img.get(info_addr, 20))
        if magic != APP_IMAGE_MAGIC:
            raise PatchError('%s: no AppImageInfo block at 0x%08X (magic '
                             '0x%08X) - is this the patched slot-%s image?'
                             % (fmt, info_addr, magic, slot))
        if (version, end, crc, btime) != (APP_IMAGE_VERSION, APP_SENTINEL_END,
                                          APP_SENTINEL_CRC, APP_SENTINEL_TIME):
            raise PatchError('%s: slot %s image does not carry the v2 '
                             'sentinels (version=%d end=0x%08X crc=0x%08X '
                             'time=0x%08X) - wrong version or already '
                             'patched' % (fmt, slot, version, end, crc, btime))

    crc = zlib.crc32(img_s19.get(base, info_addr - base)) & 0xFFFFFFFF
    crc_hex = zlib.crc32(img_hex.get(base, info_addr - base)) & 0xFFFFFFFF

    # stage the patched block: imageEnd/crc32/buildTime first, metaCrc over
    # the first 20 bytes LAST (it protects the three patched fields)
    block = bytearray(img_s19.get(info_addr, 32))
    block[APP_INFO_OFF_IMAGEEND:APP_INFO_OFF_IMAGEEND + 4] = struct.pack('<I', info_addr)
    block[APP_INFO_OFF_CRC:APP_INFO_OFF_CRC + 4] = struct.pack('<I', crc)
    block[APP_INFO_OFF_BUILDTIME:APP_INFO_OFF_BUILDTIME + 4] = struct.pack('<I', build_time)
    meta_crc = zlib.crc32(bytes(block[:APP_META_CRC_LEN])) & 0xFFFFFFFF
    block[APP_INFO_OFF_METACRC:APP_INFO_OFF_METACRC + 4] = struct.pack('<I', meta_crc)
    # the hex image can carry a different body CRC (sparse gaps) - same block
    # layout though
    block_hex = bytearray(block)
    block_hex[APP_INFO_OFF_CRC:APP_INFO_OFF_CRC + 4] = struct.pack('<I', crc_hex)
    meta_crc_hex = zlib.crc32(bytes(block_hex[:APP_META_CRC_LEN])) & 0xFFFFFFFF
    block_hex[APP_INFO_OFF_METACRC:APP_INFO_OFF_METACRC + 4] = struct.pack('<I', meta_crc_hex)

    text_s19 = write_s19(text_s19, info_addr, bytes(block))
    text_hex = write_ihex(text_hex, info_addr, bytes(block_hex))

    # verify: re-parse both files, every patched field must read back
    for fmt, text, want_crc, want_meta in (('s19', text_s19, crc, meta_crc),
                                           ('hex', text_hex, crc_hex, meta_crc_hex)):
        img = parse_s19(text) if fmt == 's19' else parse_ihex(text)
        fields = struct.unpack('<6I', img.get(info_addr, 24))
        got = (fields[2], fields[3], fields[4], fields[5])
        want = (info_addr, want_crc, build_time, want_meta)
        if got != want:
            raise PatchError('%s: fields did not land (end/crc/time/meta = %s, '
                             'want %s)' % (fmt, ['0x%08X' % v for v in got],
                                           ['0x%08X' % v for v in want]))
    print('app slot %s: imageEnd=0x%08X, crc32 [0x%08X..0x%08X) = 0x%08X, '
          'buildTime=%d, metaCrc=0x%08X (patched + verified)'
          % (slot, info_addr, base, info_addr, crc, build_time, meta_crc))

    with open(app_s19, 'w') as f:
        f.write(text_s19)
    with open(app_hex, 'w') as f:
        f.write(text_hex)


def patch_driver(driver_bin, driver_s19, driver_hex):
    """RAM driver image: imageSize = content extent behind the header (the
    .bin is the authority - it is contiguous, zero-padded between sections).
    CRC over [BASE+32, BASE+imageSize), patched big-endian together with
    imageSize into bin (direct offset), s19 and hex; re-read to verify."""
    with open(driver_bin, 'rb') as f:
        bin_data = bytearray(f.read())
    if len(bin_data) <= FLASH_DRIVER_INFO_SIZE:
        raise PatchError('driver bin too small (%d bytes, header alone is %d)'
                         % (len(bin_data), FLASH_DRIVER_INFO_SIZE))

    (img_s19, text_s19), (img_hex, text_hex) = _load([driver_s19, driver_hex])
    for fmt, img in (('s19', img_s19), ('hex', img_hex)):
        if img.max_used() <= FLASH_DRIVER_BASE:
            raise PatchError('%s: no content at the driver base 0x%08X'
                             % (fmt, FLASH_DRIVER_BASE))

    image_size = len(bin_data)
    crc = zlib.crc32(bytes(bin_data[FLASH_DRIVER_INFO_SIZE:image_size])) & 0xFFFFFFFF
    # little-endian: the Boot reads the header fields as native uint32
    crc_field = struct.pack('<I', crc)
    size_field = struct.pack('<I', image_size)
    crc_addr = FLASH_DRIVER_BASE + FLASH_DRIVER_CRC_OFF
    size_addr = FLASH_DRIVER_BASE + FLASH_DRIVER_SIZE_OFF

    # bin: header sits at file offset 0 (the image starts at the base)
    bin_data[FLASH_DRIVER_CRC_OFF:FLASH_DRIVER_CRC_OFF + 4] = crc_field
    bin_data[FLASH_DRIVER_SIZE_OFF:FLASH_DRIVER_SIZE_OFF + 4] = size_field
    with open(driver_bin, 'wb') as f:
        f.write(bytes(bin_data))

    text_s19 = write_s19(text_s19, crc_addr, crc_field)
    text_s19 = write_s19(text_s19, size_addr, size_field)
    text_hex = write_ihex(text_hex, crc_addr, crc_field)
    text_hex = write_ihex(text_hex, size_addr, size_field)

    # verify: re-parse everything, both fields must read back patched
    stored_bin = struct.unpack('<II', bytes(bin_data[FLASH_DRIVER_CRC_OFF:
                                                     FLASH_DRIVER_SIZE_OFF + 4]))
    if stored_bin != (crc, image_size):
        raise PatchError('bin: fields did not land (read %s, want (0x%08X, %d))'
                         % (['0x%08X' % v for v in stored_bin], crc, image_size))
    for fmt, text in (('s19', text_s19), ('hex', text_hex)):
        img = parse_s19(text) if fmt == 's19' else parse_ihex(text)
        stored_crc = int.from_bytes(img.get(crc_addr, 4), 'little')
        stored_size = int.from_bytes(img.get(size_addr, 4), 'little')
        if stored_crc != crc or stored_size != image_size:
            raise PatchError('%s: fields did not land (crc 0x%08X/%d, want 0x%08X/%d)'
                             % (fmt, stored_crc, stored_size, crc, image_size))
    print('driver: imageSize %d bytes, crc32 [0x%08X..0x%08X) = 0x%08X '
          '(patched + verified; tester downloads the .bin)'
          % (image_size, FLASH_DRIVER_BASE + FLASH_DRIVER_INFO_SIZE,
             FLASH_DRIVER_BASE + image_size, crc))

    with open(driver_s19, 'w') as f:
        f.write(text_s19)
    with open(driver_hex, 'w') as f:
        f.write(text_hex)


def selftest():
    """synthesize standard S2/IHEX slot images (same record layout objcopy
    emits), patch both slots, verify every patched field (imageEnd /
    crc32 / buildTime / metaCrc), then the negative gates: a wrong sentinel
    and a wrong version must be refused. Also keeps the low-level checks:
    untouched body survives byte-exact, record checksums enforced."""
    import tempfile

    def srec(addr, data):
        # standard S2: S2 <count> <addr(3)> <data> <chk>, count = 3+len+1
        cnt = 3 + len(data) + 1
        body = bytes([(addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF]) + data
        chk = (~sum([cnt] + list(body))) & 0xFF
        return 'S2%02X' % cnt + body.hex().upper() + '%02X' % chk

    def ihex_rec(addr, data):
        # one extended-linear-address record pair + data record
        hi = (addr >> 16) & 0xFFFF
        off = addr & 0xFFFF
        def line(cnt, o, rt, payload):
            chk = (-(cnt + (o >> 8) + (o & 0xFF) + rt + sum(payload))) & 0xFF
            return ':%02X%04X%02X%s%02X' % (cnt, o, rt, payload.hex().upper(), chk)
        return (line(2, 0, 0x04, struct.pack('>H', hi)) + '\n' +
                line(len(data), off, 0x00, data))

    build_time = 1797159768   # fixed epoch for the synthetic checks
    tmpdir = tempfile.mkdtemp(prefix='patch_crc_selftest_')
    body = bytes(range(0x10)) * 4

    # sentinel info block exactly as image_info.c links it (v2)
    info = struct.pack('<6I', APP_IMAGE_MAGIC, APP_IMAGE_VERSION,
                       APP_SENTINEL_END, APP_SENTINEL_CRC,
                       APP_SENTINEL_TIME, 0) + b'\xFF' * 8

    for slot in ('a', 'b'):
        cfg = APP_SLOTS[slot]
        s19_path = os.path.join(tmpdir, 'slot_%s.s19' % slot)
        hex_path = os.path.join(tmpdir, 'slot_%s.hex' % slot)
        with open(s19_path, 'w') as f:
            f.write('\n'.join([srec(cfg['base'], body),
                               srec(cfg['info'], info[:16]),
                               srec(cfg['info'] + 16, info[16:]),
                               'S9030000FC']) + '\n')
        with open(hex_path, 'w') as f:
            f.write(ihex_rec(cfg['base'], body) + '\n' +
                    ihex_rec(cfg['info'], info) + '\n:00000001FF\n')

        patch_app_slot(s19_path, hex_path, slot, build_time)

        # re-read and cross-check every patched field against the contract.
        # the image CRC means the sparse flash view: the gap between the
        # synthetic body and the info block reads back as erased (0xFF),
        # exactly what the Boot hashes on hardware
        with open(s19_path) as f:
            img = parse_s19(f.read())
        want_crc = zlib.crc32(img.get(cfg['base'], cfg['info'] - cfg['base'])) & 0xFFFFFFFF
        fields = struct.unpack('<6I', img.get(cfg['info'], 24))
        magic, version, end, crc, btime, meta = fields
        assert magic == APP_IMAGE_MAGIC and version == APP_IMAGE_VERSION, 'header broken'
        assert end == cfg['info'], 'imageEnd not patched to the slot info addr'
        assert crc == want_crc, 'crc32 patch failed: 0x%08X != 0x%08X' % (crc, want_crc)
        assert btime == build_time, 'buildTime patch failed'
        assert meta == (zlib.crc32(struct.pack('<5I', APP_IMAGE_MAGIC,
                                               APP_IMAGE_VERSION, cfg['info'],
                                               want_crc, build_time)) & 0xFFFFFFFF), \
            'metaCrc does not cover the first 20 bytes'
        # the untouched image body must survive byte-exact
        assert img.get(cfg['base'], len(body)) == body, 'body corrupted'
        # every emitted record must carry a valid checksum
        with open(s19_path) as f:
            for line_ in f.read().splitlines():
                parts = _srec_parts(line_.strip())
                if parts is not None:
                    _, count, raw = parts
                    assert raw[-1] == (~(count + sum(raw[:-1]))) & 0xFF, 'record checksum broken'
        print('selftest slot %s OK (end=0x%08X crc=0x%08X time=%d meta=0x%08X)'
              % (slot, end, crc, btime, meta))

    # negative gate 1: a non-sentinel crc field must be refused (double patch)
    cfg = APP_SLOTS['a']
    info_bad = struct.pack('<6I', APP_IMAGE_MAGIC, APP_IMAGE_VERSION,
                           cfg['info'], 0xDEADBEEF, APP_SENTINEL_TIME, 0) + b'\xFF' * 8
    bad_path = os.path.join(tmpdir, 'bad.s19')
    with open(bad_path, 'w') as f:
        f.write('\n'.join([srec(cfg['base'], body),
                           srec(cfg['info'], info_bad[:16]),
                           srec(cfg['info'] + 16, info_bad[16:])]) + '\n')
    try:
        patch_app_slot(bad_path, bad_path, 'a', build_time)
        assert False, 'already-patched image was accepted'
    except PatchError:
        pass

    # negative gate 2: a v1 image (version 1, "PATC" only) must be refused
    info_v1 = struct.pack('<6I', APP_IMAGE_MAGIC, 1,
                          APP_SENTINEL_END, APP_SENTINEL_CRC,
                          APP_SENTINEL_TIME, 0) + b'\xFF' * 8
    v1_path = os.path.join(tmpdir, 'v1.s19')
    with open(v1_path, 'w') as f:
        f.write('\n'.join([srec(cfg['base'], body),
                           srec(cfg['info'], info_v1[:16]),
                           srec(cfg['info'] + 16, info_v1[16:])]) + '\n')
    try:
        patch_app_slot(v1_path, v1_path, 'a', build_time)
        assert False, 'v1 image was accepted'
    except PatchError:
        pass

    # corrupt-checksum rejection (parser hardening, unchanged behavior)
    lines = []
    with open(os.path.join(tmpdir, 'slot_a.s19')) as f:
        lines = f.read().splitlines()
    lines[0] = lines[0][:-2] + '00'   # break the checksum of the first record
    try:
        parse_s19('\n'.join(lines) + '\n')
        assert False, 'corrupt checksum was accepted'
    except PatchError:
        pass

    print('selftest OK (both slots: imageEnd/crc32/buildTime/metaCrc patched, '
          'verified; sentinel + version gates enforced)')


def main(argv):
    if len(argv) >= 2 and argv[1] == 'selftest':
        selftest()
        return 0
    if len(argv) >= 6 and argv[1] == 'app' and argv[2] == '--slot':
        slot = argv[3].lower()
        if slot not in APP_SLOTS:
            print('unknown slot %r - use --slot a|b' % argv[3])
            return 1
        patch_app_slot(argv[4], argv[5], slot, git_head_epoch())
        return 0
    if len(argv) >= 5 and argv[1] == 'driver':
        patch_driver(argv[2], argv[3], argv[4])
        return 0
    print(__doc__)
    return 1


if __name__ == '__main__':
    sys.exit(main(sys.argv))

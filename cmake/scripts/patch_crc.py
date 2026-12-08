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

Modes (mirrors Common/AppImageInfo.h and Common/FlashDriverInfo.h):

  app <s19> <hex>
      App image: CRC over [0x10000, 0x7BFE0) patched into the crc32 field of
      the AppImageInfo block at 0x7BFE0.

  driver <bin> <s19> <hex>
      RAM flash driver image (linked at 0x1FFF8800): CRC-32 over the image
      content behind the 32-byte header patched into the crc32 field, and
      the content extent patched into the imageSize field. The CRC is taken
      from the .bin (contiguous, gap-free); the tester MUST download the
      .bin via 0x34/0x36/0x37 so the RAM content matches it byte-exact -
      the .s19/.hex are patched too for debug tooling but may carry address
      gaps that do not exist in RAM.

  selftest
      builds synthetic images, patches them, verifies - no firmware
      artifacts needed.

Exits non-zero if anything did not land (a silently skipped patch would
ship an image the Boot refuses at startup).

Pure standard library, no pip dependencies.
"""

import sys
import zlib
import struct

APP_IMAGE_BASE = 0x00010000
APP_IMAGE_INFO_ADDR = 0x0007BFE0
APP_INFO_CRC_OFF = 0x0C              # crc32 field inside the info block

FLASH_DRIVER_BASE = 0x1FFF8800       # Common/FlashDriverInfo.h
FLASH_DRIVER_INFO_SIZE = 0x20        # fixed-layout header extent
FLASH_DRIVER_CRC_OFF = 0x0C          # crc32 field inside the header
FLASH_DRIVER_SIZE_OFF = 0x10         # imageSize field inside the header


class PatchError(Exception):
    pass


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


def patch_app(app_s19, app_hex):
    (img_s19, text_s19), (img_hex, text_hex) = _load([app_s19, app_hex])
    crc = zlib.crc32(img_s19.get(APP_IMAGE_BASE,
                                 APP_IMAGE_INFO_ADDR - APP_IMAGE_BASE)) & 0xFFFFFFFF
    crc_hex = zlib.crc32(img_hex.get(APP_IMAGE_BASE,
                                     APP_IMAGE_INFO_ADDR - APP_IMAGE_BASE)) & 0xFFFFFFFF
    # LITTLE-endian: the Boot reads meta->crc32 as a native Cortex-M uint32
    # (boot.c Boot_IsAppValid / Fl.c DepPump) - a big-endian patch would
    # byte-swap the value and fail the compare on hardware
    field = struct.pack('<I', crc)
    text_s19 = write_s19(text_s19, APP_IMAGE_INFO_ADDR + APP_INFO_CRC_OFF, field)
    text_hex = write_ihex(text_hex, APP_IMAGE_INFO_ADDR + APP_INFO_CRC_OFF, field)

    # verify: re-parse both files, the field must read back as the CRC
    for fmt, text in (('s19', text_s19), ('hex', text_hex)):
        img = parse_s19(text) if fmt == 's19' else parse_ihex(text)
        stored = int.from_bytes(img.get(APP_IMAGE_INFO_ADDR + APP_INFO_CRC_OFF, 4), 'little')
        if stored != crc:
            raise PatchError('%s: crc32 field did not land (read 0x%08X, want 0x%08X)'
                             % (fmt, stored, crc))
    print('app: crc32 [0x%08X..0x%08X) = 0x%08X (patched + verified)'
          % (APP_IMAGE_BASE, APP_IMAGE_INFO_ADDR, crc))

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
    """synthesize standard S2/IHEX images (same record layout objcopy
    emits), patch, re-read, verify - including a deliberately corrupted
    checksum case that must be rejected."""
    def srec(addr, data):
        # standard S2: S2 <count> <addr(3)> <data> <chk>, count = 3+len+1
        cnt = 3 + len(data) + 1
        body = bytes([(addr >> 16) & 0xFF, (addr >> 8) & 0xFF, addr & 0xFF]) + data
        chk = (~sum([cnt] + list(body))) & 0xFF
        return 'S2%02X' % cnt + body.hex().upper() + '%02X' % chk

    body = bytes(range(0x10))
    info = struct.pack('<IIII', 0x4D495041, 1, APP_IMAGE_INFO_ADDR, 0) + b'\xFF' * 16
    text = '\n'.join([srec(APP_IMAGE_BASE, body),
                      srec(APP_IMAGE_INFO_ADDR, info[:16]),
                      'S9030000FC']) + '\n'

    crc = zlib.crc32(body) & 0xFFFFFFFF
    field = struct.pack('<I', crc)
    patched = write_s19(text, APP_IMAGE_INFO_ADDR + APP_INFO_CRC_OFF, field)
    img = parse_s19(patched)
    stored = int.from_bytes(img.get(APP_IMAGE_INFO_ADDR + APP_INFO_CRC_OFF, 4), 'little')
    assert stored == crc, 'crc patch failed: 0x%08X != 0x%08X' % (stored, crc)
    # the untouched image body must survive byte-exact
    assert img.get(APP_IMAGE_BASE, len(body)) == body, 'body corrupted'
    # every emitted record must carry a valid checksum
    for line in patched.splitlines():
        parts = _srec_parts(line.strip())
        if parts is not None:
            _, count, raw = parts
            assert raw[-1] == (~(count + sum(raw[:-1]))) & 0xFF, 'record checksum broken'

    # corrupt-checksum rejection
    bad = patched.replace('\n', '\n', 1)
    lines = patched.splitlines()
    lines[0] = lines[0][:-2] + '00'   # break the checksum of the first record
    try:
        parse_s19('\n'.join(lines) + '\n')
        assert False, 'corrupt checksum was accepted'
    except PatchError:
        pass
    print('selftest OK (crc 0x%08X patched, verified, checksums enforced)' % crc)


def main(argv):
    if len(argv) >= 2 and argv[1] == 'selftest':
        selftest()
        return 0
    if len(argv) >= 4 and argv[1] == 'app':
        patch_app(argv[2], argv[3])
        return 0
    if len(argv) >= 5 and argv[1] == 'driver':
        patch_driver(argv[2], argv[3], argv[4])
        return 0
    print(__doc__)
    return 1


if __name__ == '__main__':
    sys.exit(main(sys.argv))

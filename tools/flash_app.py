#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
S32K144_QSAR UDS flashing tester (PC side).

Flashes the App image into ONE of the two A/B slots of a board running the
QSAR bootloader, following the exact flow the firmware implements (see
Documents/Memory_Map.md):

  0. unlock both security gates       27 01/02 in the App extended session
                                      (arms the 10 02 handover, NRC 0x33
                                      while locked), then 27 03/04 in the
                                      Boot programming session (arms the
                                      31/34/36/37 flashing services; the
                                      handover reset cleared the security
                                      state, so the Boot re-authenticates)
  1. enter programming session        10 02 -> 50 02 (direct in Boot, or via
                                      App handover: App resets silently and
                                      Boot announces the 50 02)
  2. ask for the download target      31 FF03 -> both slots (valid, buildTime)
                                      + the suggested target slot; --slot
                                      overrides, the firmware rule is default
  3. download the RAM flash driver    34/36/37 to 0x1FFF8800 (no flash touched)
  4. checksum + start the driver      31 0202 -> PASS, 31 FF02 -> PASS
  5. erase the target slot            31 FF00 (erase ledger: exact 34 range;
                                      the only valid slot is NRC-refused)
  6. download the slot span           34/36/37 to the slot base, whole 216KB
                                      span (gaps filled 0xFF, info block
                                      at the slot tail included)
  7. checksum + dependency check      31 0202 -> PASS, 31 FF01 -> PASS (the
                                      Boot commits the activation: journal)
  8. reset                            11 01 -> Boot CRC-validates -> jumps

OTA flow = one slot per run (the 31 FF03 target alternates between runs).
Factory flow = --factory: the same session loops a second time after the
reset, flashing BOTH slots (the fresh App re-hands over via 10 03/10 02 and
31 FF03 then names the other slot).

The slot span is reconstructed from the patched slot artifact (.hex OR .s19,
auto-detected): 0xFF everywhere without content, the AppImageInfo block at
the slot tail included. The script self-checks the patched metadata
(magic/version/imageEnd/buildTime/metaCrc + whole-span CRC) exactly the way
Boot_IsAppValid will after the reset, before touching the board.

Transport: minimal tester-side ISO-TP over classic CAN (TX single/first/
consecutive frames with flow-control handling; RX single frames AND
multi-frame reassembly (the 31 FF03 slot-status record is a 15-byte
FF+CF response). Depends only on python-can:

    pip install python-can

The PEAK driver must be installed (PCANBasic.dll loadable); verify the bus
with PCANView first.

Usage (from the repo root, build artifacts in cmake/build):

    python tools/flash_app.py --app-a cmake/build/S32K144_QSAR_A.hex \
                              --app-b cmake/build/S32K144_QSAR_B.hex \
                              --driver cmake/build/S32K144_FlashDriver.bin

Other adapters: --interface/--channel/--bitrate are passed to python-can
(e.g. --interface slcan --channel COM7 for a CANable in slcan mode).
"""

import argparse
import os
import struct
import sys
import time
import zlib

import can


def prime_pcan_library():
    """python-can loads PCANBasic.dll via ctypes.util.find_library, which
    scans PATH. A DLL installed by the PEAN driver setup (System32) always
    matches the running kernel driver - prefer it. Only when no system copy
    exists do we fall back to the copy kept next to this script (tools/PCAN/)
    by prepending its folder to PATH. Never shadow a matched system pair."""
    windir = os.environ.get("SystemRoot", r"C:\Windows")
    for sysdir in (os.path.join(windir, "System32"), os.path.join(windir, "SysWOW64")):
        if os.path.isfile(os.path.join(sysdir, "PCANBasic.dll")):
            return None
    here = os.path.dirname(os.path.abspath(__file__))
    candidate = os.path.join(here, "PCAN", "PCANBasic.dll")
    if os.path.isfile(candidate):
        os.environ["PATH"] = os.path.dirname(candidate) + os.pathsep + os.environ.get("PATH", "")
        return candidate
    return None

# ---------------------------------------------------------------- constants
REQ_ID = 0x7E0
RSP_ID = 0x7E8

# slot geometry (Common/AppSlots.h) + AppImageInfo v2 (Common/AppImageInfo.h)
SLOTS = {
    "a": {"base": 0x00010000, "end": 0x00046000, "info": 0x00045FE0},
    "b": {"base": 0x00046000, "end": 0x0007C000, "info": 0x0007BFE0},
}
APP_MAGIC = 0x4D495041        # "APIM", little-endian word
APP_VERSION = 0x0002
APP_META_CRC_LEN = 0x14       # metaCrc input: magic..buildTime
APP_INFO_SIZE = 0x20

DRV_BASE = 0x1FFF8800         # SRAM_L flash driver area
DRV_MIN = 0x100
DRV_MAX = 0x4000

SECTOR = 0x1000

NRC_NAMES = {
    0x10: "generalReject",
    0x11: "serviceNotSupported",
    0x12: "subFunctionNotSupportedInActiveSession",
    0x13: "incorrectMessageLengthOrInvalidFormat",
    0x22: "conditionsNotCorrect",
    0x24: "requestSequenceError",
    0x31: "requestOutOfRange",
    0x33: "securityAccessDenied",
    0x35: "invalidKey",
    0x36: "excessNumberOfAttempts",
    0x37: "requiredTimeDelayNotExpired",
    0x70: "uploadDownloadNotAccepted",
    0x71: "transferDataSuspended",
    0x72: "generalProgrammingFailure",
    0x73: "wrongBlockSequenceCounter",
    0x78: "requestCorrectlyReceived-ResponsePending",
}

# Security Access (27) demo algorithms - must mirror the firmware exactly:
# App/src/uds_sec.c (levels 01/02) and Boot/src/boot_security.c (03/04).
SEC16_KEY_XOR = 0x5A17
SEC32_KEY_XOR = 0x9E3779B9


def key16(seed):
    """App sendKey: rotate-left-3 then XOR, 16-bit."""
    return (((seed << 3) & 0xFFFF) | (seed >> 13)) ^ SEC16_KEY_XOR


def key32(seed):
    """Boot sendKey: rotate-left-7 then XOR, 32-bit."""
    return (((seed << 7) & 0xFFFFFFFF) | (seed >> 25)) ^ SEC32_KEY_XOR


def log(msg):
    print(msg, flush=True)


def be32(value):
    return list(struct.pack(">I", value))


def nrc_desc(rsp):
    if rsp and rsp[0] == 0x7F and len(rsp) >= 3:
        return "NRC 0x%02X (%s)" % (rsp[2], NRC_NAMES.get(rsp[2], "reserved"))
    return "response %s" % " ".join("%02X" % b for b in rsp)


# ----------------------------------------------- firmware image records in
def load_image_records(path):
    """Parse an Intel HEX (.hex, ':' records) OR Motorola S-record (.s19,
    S1/S2/S3) firmware file into {addr: byte}. The tester accepts either
    artifact - both are patched by patch_crc.py."""
    mem = {}
    base = 0
    with open(path, "r") as f:
        text = f.read()
    if text.lstrip().startswith(":"):
        for lineno, line in enumerate(text.splitlines(), 1):
            line = line.strip()
            if not line:
                continue
            if not line.startswith(":"):
                raise ValueError("%s:%d: not an Intel HEX record" % (path, lineno))
            byte_count = int(line[1:3], 16)
            addr = int(line[3:7], 16)
            rec_type = int(line[7:9], 16)
            payload = bytes.fromhex(line[9:9 + 2 * byte_count])
            if rec_type == 0x00:            # data
                for i, b in enumerate(payload):
                    mem[base + addr + i] = b
            elif rec_type == 0x01:          # EOF
                break
            elif rec_type == 0x02:          # extended segment address
                base = int(line[9:13], 16) << 4
            elif rec_type == 0x04:          # extended linear address
                base = int(line[9:13], 16) << 16
            elif rec_type == 0x03:          # start address: ignore
                pass
            else:
                raise ValueError("%s:%d: unknown record type 0x%02X"
                                 % (path, lineno, rec_type))
        return mem
    for lineno, line in enumerate(text.splitlines(), 1):
        line = line.strip()
        if len(line) < 4 or line[0] != "S" or line[1] not in "123":
            continue
        count = int(line[2:4], 16)
        raw = bytes.fromhex(line[4:4 + count * 2])
        if len(raw) != count:
            raise ValueError("%s:%d: S-record byte count mismatch" % (path, lineno))
        chk = raw[-1]
        if chk != (~(count + sum(raw[:-1]))) & 0xFF:
            raise ValueError("%s:%d: S-record checksum mismatch" % (path, lineno))
        kind = int(line[1])
        addr_width = kind + 1
        addr = int.from_bytes(raw[:addr_width], "big")
        for i, b in enumerate(raw[addr_width:count - 1]):
            mem[addr + i] = b
    return mem


def build_app_span(image_path, slot):
    """Rebuild the full [slotBase, slotEnd) flash span of one A/B slot from
    the patched artifact (.hex or .s19).

    Gaps are 0xFF (the erased pattern - identical content in flash after the
    download). Validates the AppImageInfo block completely - magic, version,
    imageEnd, buildTime sanity, metaCrc over the first 20 bytes and the
    patched whole-image CRC - exactly the way Boot_IsAppValid() will after
    the reset."""
    cfg = SLOTS[slot]
    slot_base, slot_end, info_addr = cfg["base"], cfg["end"], cfg["info"]
    slot_span = slot_end - slot_base          # 0x36000, 54 sectors of 4KB
    span = bytearray([0xFF] * slot_span)
    mem = load_image_records(image_path)
    if not mem:
        raise ValueError("no content records in %s" % image_path)
    lo, hi = min(mem), max(mem)
    if lo < slot_base or hi >= slot_end:
        raise ValueError("%s: content [0x%X..0x%X] outside slot %s "
                         "[0x%X..0x%X] - wrong artifact for this slot?"
                         % (image_path, lo, hi, slot.upper(),
                            slot_base, slot_end - 1))
    for addr, value in mem.items():
        span[addr - slot_base] = value

    info = span[info_addr - slot_base: info_addr - slot_base + APP_INFO_SIZE]
    magic, version, image_end, crc, build_time, meta_crc = struct.unpack_from("<6I", info, 0)
    if magic != APP_MAGIC:
        raise ValueError("AppImageInfo block not present/patched in %s "
                         "(magic 0x%08X at 0x%X) - flash the patched "
                         "S32K144_QSAR_%s artifact, not a raw binary"
                         % (image_path, magic, info_addr, slot.upper()))
    if version != APP_VERSION or image_end != info_addr:
        raise ValueError("AppImageInfo mismatch: version=%d imageEnd=0x%X "
                         "(want v%d @0x%X)"
                         % (version, image_end, APP_VERSION, info_addr))
    if build_time == 0 or build_time == 0xFFFFFFFF:
        raise ValueError("buildTime not patched (0x%X) - run patch_crc.py "
                         "app --slot %s" % (build_time, slot))
    calc_meta = zlib.crc32(info[:APP_META_CRC_LEN]) & 0xFFFFFFFF
    if calc_meta != meta_crc:
        raise ValueError("metaCrc 0x%08X != computed 0x%08X over the info "
                         "block's first %d bytes - artifact out of sync"
                         % (meta_crc, calc_meta, APP_META_CRC_LEN))
    calc = zlib.crc32(span[: info_addr - slot_base]) & 0xFFFFFFFF
    if calc != crc:
        raise ValueError("patched CRC 0x%08X != computed 0x%08X over "
                         "[0x%X..0x%X) - artifact/patch out of sync"
                         % (crc, calc, slot_base, info_addr))
    log("app span slot %s: %d bytes from %s, buildTime=%d, info CRC 0x%08X "
        "verified" % (slot.upper(), slot_span, os.path.basename(image_path),
                      build_time, crc))
    return span


# --------------------------------------------------- minimal tester ISO-TP
class IsoTp:
    """Tester-side transport. TX: SF/FF/CF with FC honoring (BS/STmin).
    RX: single frames AND multi-frame reassembly (FF -> FC 30 00 00 -> CFs,
    e.g. the 15-byte 31 FF03 slot-status record - the only multi-frame
    response of this protocol so far)."""

    def __init__(self, bus, req_id=REQ_ID, rsp_id=RSP_ID, min_stmin_s=0.0):
        self.bus = bus
        self.req_id = req_id
        self.rsp_id = rsp_id
        self.min_stmin_s = min_stmin_s   # tester-side pacing floor (ISO-legal:
                                         # the advertised STmin is a minimum)
        self.fc_retry_count = 0

    def _send_frame(self, data):
        self.bus.send(can.Message(
            arbitration_id=self.req_id, data=data, dlc=len(data),
            is_extended_id=False), timeout=1.0)

    @staticmethod
    def _stmin_seconds(stmin):
        if stmin <= 0x7F:
            return stmin / 1000.0
        if 0xF1 <= stmin <= 0xF9:
            return (stmin - 0xF0) / 10000.0
        return 0.0

    def send(self, payload, fc_retries=2):
        """Send a request payload (<= 4095 bytes) as SF or FF+CFs. If the FC
        never shows up, the whole payload is resent: the ECU re-accepts a new
        FF unconditionally (CanTp_ProcessFirstFrame has no state gate), so a
        lost or double-confirmed FC on the ECU side self-heals here."""
        for attempt in range(fc_retries + 1):
            try:
                self._send_once(payload)
                return
            except TimeoutError:
                if attempt == fc_retries:
                    raise
                self.fc_retry_count += 1
                time.sleep(0.05)

    def _send_once(self, payload):
        if len(payload) <= 7:
            frame = [0x00 | len(payload)] + list(payload)
            self._send_frame(frame + [0xFF] * (8 - len(frame)))
            return
        if len(payload) > 0xFFF:
            raise ValueError("payload too long for classic ISO-TP: %d" % len(payload))
        first = [0x10 | (len(payload) >> 8), len(payload) & 0xFF] + list(payload[:6])
        self._send_frame(first)
        block_size, stmin = self._wait_flow_control()
        sn = 1
        offset = 6
        sent_in_block = 0
        while offset < len(payload):
            if sent_in_block > 0:
                time.sleep(max(self._stmin_seconds(stmin), self.min_stmin_s))
            chunk = payload[offset:offset + 7]
            frame = [0x20 | (sn & 0x0F)] + list(chunk)
            self._send_frame(frame + [0xFF] * (8 - len(frame)))
            sn = (sn + 1) & 0x0F
            offset += len(chunk)
            sent_in_block += 1
            if block_size and sent_in_block >= block_size and offset < len(payload):
                block_size, stmin = self._wait_flow_control()
                sent_in_block = 0

    def _wait_flow_control(self):
        deadline = time.time() + 1.0
        while time.time() < deadline:
            msg = self.bus.recv(timeout=deadline - time.time())
            if msg is None or msg.arbitration_id != self.rsp_id:
                continue
            d = list(msg.data)
            if (d[0] >> 4) == 0x3:
                frame_type = d[0] & 0x0F
                if frame_type == 0x0:              # 30 BS STmin: continue
                    return d[1], d[2]
                if frame_type == 0x1:              # 31: wait
                    deadline = time.time() + 1.0
                    continue
                raise RuntimeError("flow control overflow (0x32) from ECU")
        raise TimeoutError("no flow control frame from ECU")

    def recv(self, timeout):
        """Receive one response payload (single frame, or FF+CF reassembly),
        or None on timeout. The full window is honored even when bus.recv
        returns immediately (non-blocking backends): an empty read must not
        end the wait early."""
        deadline = time.time() + timeout
        mf_total = 0        # multi-frame state: 0 = idle (no FF seen)
        mf_buf = None
        mf_cf_count = 0     # consecutive frames accepted so far (SN check)
        while True:
            remaining = deadline - time.time()
            if remaining <= 0:
                return None
            msg = self.bus.recv(timeout=remaining)
            if msg is None:
                continue
            if msg.arbitration_id != self.rsp_id:
                continue
            d = list(msg.data)
            pci = d[0] >> 4
            if pci == 0x0:                               # single frame
                return d[1:1 + (d[0] & 0x0F)]
            if pci == 0x1:                               # first frame
                mf_total = ((d[0] & 0x0F) << 8) | d[1]
                mf_buf = bytearray(d[2:2 + min(6, mf_total)])
                mf_cf_count = 0
                # BS=0 / STmin=0: the ECU streams every CF back-to-back
                self._send_frame([0x30, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF])
                continue
            if pci == 0x2 and mf_buf is not None:        # consecutive frame
                sn = d[0] & 0x0F
                if sn != ((mf_cf_count + 1) & 0x0F):
                    raise RuntimeError("wrong CF sequence number %d (want %d) "
                                       "after %d/%d bytes"
                                       % (sn, (mf_cf_count + 1) & 0x0F,
                                          len(mf_buf), mf_total))
                mf_cf_count += 1
                mf_buf.extend(d[1:1 + min(7, mf_total - len(mf_buf))])
                if len(mf_buf) >= mf_total:
                    return bytes(mf_buf)
                continue
            # flow-control or stray frames while collecting: ignore


# ----------------------------------------------------------------- UDS app
class UdsTester:
    def __init__(self, tp):
        self.tp = tp

    def request(self, payload, timeout=0.5, job_timeout=30.0, quiet=False):
        """Send a request, ride out 7F xx 78 pending NRCs, return the final
        response. Raises with a readable message on timeout or negative."""
        self.tp.send(payload)
        deadline = time.time() + job_timeout
        while True:
            rsp = self.tp.recv(timeout=min(timeout, max(0.05, deadline - time.time())))
            if rsp is None:
                raise TimeoutError("no response to %s"
                                   % " ".join("%02X" % b for b in payload[:4]))
            if rsp[0] == 0x7F and len(rsp) >= 3 and rsp[2] == 0x78:
                if not quiet:
                    log("    pending (job running)...")
                # the ECU repeats the pending NRC every ~1s
                # (UDS_PENDING_REPEAT_PERIOD_MS): widen the per-recv window
                # so the silence between two 78s is always covered
                timeout = max(timeout, 1.5)
                continue
            if rsp[0] == 0x7F:
                raise RuntimeError("request %s rejected: %s"
                                   % (" ".join("%02X" % b for b in payload[:4]),
                                      nrc_desc(rsp)))
            return rsp

    def expect(self, payload, expected_head, **kwargs):
        rsp = self.request(payload, **kwargs)
        if list(rsp[:len(expected_head)]) != list(expected_head):
            raise RuntimeError("unexpected response %s, wanted %s"
                               % (nrc_desc(rsp),
                                  " ".join("%02X" % b for b in expected_head)))
        return rsp


def _security_roundtrip(u, payload):
    """One 27 exchange (no pending possible on 27): send, wait, return the
    raw response - the caller interprets positives AND negatives."""
    u.tp.send(payload)
    rsp = u.tp.recv(timeout=1.0)
    if rsp is None:
        raise TimeoutError("no response to %s"
                           % " ".join("%02X" % b for b in payload))
    return rsp


def security_unlock(u, seed_sid, key_sid, derive, seed_len, label):
    """Security Access exchange (27 <seedSid> -> 27 <keySid>).

    NRC 0x11 on the seed request means the board runs a pre-security build
    (no config registered) - there is no gate, so the unlock is skipped and
    the flow continues. Any other negative aborts with its NRC name: 0x24
    (key without seed - internal bug), 0x35/0x36/0x37 (wrong key / locked
    out / delay running - wait 10s or re-power the board).

    An all-zero seed means the ECU is already unlocked (firmware convention):
    the sendKey step is skipped - sending a key there would answer 0x24."""
    rsp = _security_roundtrip(u, [0x27, seed_sid])
    if rsp[0] == 0x7F:
        if len(rsp) >= 3 and rsp[2] == 0x11:
            log("    %s: 27 refused (NRC 0x11) - pre-security build, "
                "no gate to unlock" % label)
            return False
        raise RuntimeError("%s unlock failed: %s" % (label, nrc_desc(rsp)))
    if list(rsp[:2]) != [0x67, seed_sid] or len(rsp) != 2 + seed_len:
        raise RuntimeError("%s: unexpected 27 %02X response %s"
                           % (label, seed_sid, nrc_desc(rsp)))

    seed = int.from_bytes(bytes(rsp[2:]), "big")
    if seed == 0:
        log("    %s: zero seed - already unlocked" % label)
        return True

    key = derive(seed)
    log("    %s: seed 0x%0*X -> key 0x%0*X"
        % (label, seed_len * 2, seed, seed_len * 2, key))
    rsp = _security_roundtrip(u, [0x27, key_sid] + list(key.to_bytes(seed_len, "big")))
    if list(rsp[:2]) != [0x67, key_sid]:
        raise RuntimeError("%s sendKey rejected: %s" % (label, nrc_desc(rsp)))
    log("    %s: unlocked (%02X %02X accepted)" % (label, 0x67, key_sid))
    return True


def security_unlock_app(u):
    """App gate: 27 01/02 arms the 10 02 programming handover."""
    return security_unlock(u, 0x01, 0x02, key16, 2, "app handover gate")


def security_unlock_boot(u):
    """Boot gate: 27 03/04 arms the flashing services (31/34/36/37)."""
    return security_unlock(u, 0x03, 0x04, key32, 4, "flashing services")


def reset_ecu(u):
    """11 01 first: whatever state the board is in (armed driver, half-closed
    download, running App), a reset brings it to a known place - the App if
    valid, the flashing session otherwise. The response precedes the reset."""
    log("[0] resetting the ECU (11 01) for a clean start...")
    u.tp.send([0x11, 0x01])
    deadline = time.time() + 1.0
    while time.time() < deadline:
        rsp = u.tp.recv(timeout=min(0.3, deadline - time.time()))
        if rsp is not None and list(rsp[:2]) == [0x51, 0x01]:
            break
    time.sleep(1.0)   # board reset + Boot init (no OLED on the flashing paths)


def enter_flash_session(u, mode="auto"):
    """Enter the Boot programming session, unlocked for flashing.

    auto/app: probe with 10 03 first. A running App answers 50 03 (it needs
    the extended session before handing over - default->programming alone is
    NRC 0x24), then 27 01/02 unlock the handover gate and 10 02 makes it
    write the handshake and reset silently while the Boot announces the
    50 02 after restart. A parked Boot refuses 10 03 with NRC 0x12; a plain
    10 02 then answers 50 02 directly. Silence means the App is still coming
    up (its OLED path costs seconds) - keep probing for a while before
    concluding.
    boot: skip the probe (board known to sit in the Boot flashing session).

    After the 50 02 in every path the Boot flashing services are unlocked
    (27 03/04): the security state died with the handover reset, and this
    also covers the stale-session recovery, which re-enters through this
    function."""
    log("[1] entering programming session...")

    if mode != "boot":
        deadline = time.time() + 8.0
        routed = False
        while time.time() < deadline and not routed:
            u.tp.send([0x10, 0x03])
            rsp = u.tp.recv(timeout=0.5)
            if rsp is not None and list(rsp[:2]) == [0x50, 0x03]:
                log("    App alive (50 03) - unlocking the handover, then 10 02")
                security_unlock_app(u)
                u.tp.send([0x10, 0x02])
                routed = True
            elif rsp is not None and rsp[0] == 0x7F:
                if mode == "app":
                    raise RuntimeError("no App answering 10 03: %s" % nrc_desc(rsp))
                log("    probe refused (%s) - talking to the Boot directly" % nrc_desc(rsp))
                u.tp.send([0x10, 0x02])
                routed = True
            # silence (App still resetting/drawing): re-probe until deadline
        if not routed:
            if mode == "app":
                raise TimeoutError("no answer to 10 03 - is the App running?")
            log("    no answer to 10 03 - trying the Boot directly")
            u.tp.send([0x10, 0x02])
    else:
        u.tp.send([0x10, 0x02])

    deadline = time.time() + 6.0     # covers app reset + boot init + announce
    while time.time() < deadline:
        rsp = u.tp.recv(timeout=min(0.5, deadline - time.time()))
        if rsp is None:
            continue
        if list(rsp[:2]) == [0x50, 0x02]:
            log("    in programming session (50 02)")
            # fresh session, fresh lock: the flashing services stay NRC
            # 0x33-gated until this succeeds
            security_unlock_boot(u)
            return
        if rsp[0] == 0x7F:
            raise RuntimeError("session entry refused: %s" % nrc_desc(rsp))
    raise TimeoutError("no 50 02 - is the board on the bus with Boot running?")


def download(u, addr, data, label):
    """34/36/37 download with block counters. The advertised maxNumberOfBlock
    length covers the whole 36 message (SID + counter + data), and the ECU's
    FF parser only accepts the 12-bit length form, so the data chunk is
    max_msg - 2 (classic ISO-TP caps the message at 4095 anyway)."""
    rsp = u.expect([0x34, 0x44] + be32(addr) + be32(len(data)), [0x74])
    max_msg = (rsp[2] << 8) | rsp[3] if len(rsp) >= 4 else 4095
    chunk_size = max_msg - 2
    log("    74 accepted, max message = %d, chunk = %d bytes"
        % (max_msg, chunk_size))
    counter = 1
    total = len(data)
    done = 0
    while done < total:
        chunk = data[done:done + chunk_size]
        rsp = u.expect([0x36, counter] + list(chunk), [0x76, counter],
                       timeout=1.0, quiet=True)
        done += len(chunk)
        counter = (counter + 1) & 0xFF
        if (done // chunk_size) % 16 == 0 or done >= total:
            log("    %s: %d / %d bytes" % (label, done, total))
    u.expect([0x37], [0x77], quiet=True)


def read_slot_status(u):
    """31 01 FF 03 readSlotStatus: both slots' metadata validity + buildTime
    and the firmware's suggested download target. Needs no flash driver
    (pure metadata reads), only the unlocked flashing-services gate."""
    rsp = u.expect([0x31, 0x01, 0xFF, 0x03],
                   [0x71, 0x01, 0xFF, 0x03], job_timeout=10)
    if len(rsp) != 15:
        raise RuntimeError("31 FF03 response is %d bytes, want 15" % len(rsp))
    # 71 01 FF 03 | validA validB | timeA(4,BE) timeB(4,BE) | target
    valid_a, valid_b = rsp[4], rsp[5]
    time_a = int.from_bytes(bytes(rsp[6:10]), "big")
    time_b = int.from_bytes(bytes(rsp[10:14]), "big")
    target = rsp[14]
    log("    slots: A valid=%d buildTime=%s, B valid=%d buildTime=%s, "
        "target=%s"
        % (valid_a,
           str(time_a) if valid_a else "n/a",
           valid_b,
           str(time_b) if valid_b else "n/a",
           "AB"[target] if target in (0, 1) else "0x%02X" % target))
    return {"valid_a": valid_a, "valid_b": valid_b,
            "time_a": time_a, "time_b": time_b, "target": target}


def flash_one_slot(u, args, driver, artifacts, pass_no):
    """One complete slot flashing pass: session entry (fresh in every pass -
    the 11 01 between passes lands in the Boot or the flashed App), 31 FF03
    target, driver download, per-slot erase/download/verify/commit, reset."""
    enter_flash_session(u, mode=args.mode)

    # ---- pick the target slot: --slot forces, 31 FF03 decides by default.
    # The firmware rule: a metadata-invalid slot first (factory/recovery),
    # otherwise the non-active one (the journal-activated image stays as the
    # rollback copy). FF03 also cross-checks what the artifacts were built
    # for before anything is erased.
    log("[%d] reading A/B slot status (31 FF03)..." % pass_no)
    status = read_slot_status(u)
    if args.slot is not None:
        slot = args.slot
        log("    slot override: %s (firmware suggested %s)"
            % (slot.upper(), "AB"[status["target"]]))
    else:
        if status["target"] not in (0, 1):
            raise RuntimeError("31 FF03 returned an invalid target slot 0x%02X"
                               % status["target"])
        slot = "ab"[status["target"]]
    cfg = SLOTS[slot]
    slot_base, slot_end = cfg["base"], cfg["end"]
    slot_span = slot_end - slot_base
    span = build_app_span(artifacts[slot], slot)

    # ---- flash driver into SRAM, checksum, start (arms the session).
    # 0x24 on the 34 means the ECU is in a stale session (armed driver from
    # a previous run, or a half-closed download). 11 01 clears it: the reset
    # lands on the App if valid (hand over again) or the flashing session -
    # both are clean, so the full flow simply restarts once.
    log("[%d] downloading RAM flash driver to 0x1FFF8800..." % pass_no)
    try:
        download(u, DRV_BASE, driver, "driver")
    except RuntimeError as exc:
        if "0x24" not in str(exc):
            raise
        log("    34 refused (0x24) - stale session: recovering via 11 01")
        reset_ecu(u)
        enter_flash_session(u, mode="auto")
        log("[%d] retrying RAM flash driver download..." % pass_no)
        download(u, DRV_BASE, driver, "driver")   # fresh session: must pass

    log("[%d] checksum + start driver..." % pass_no)
    u.expect([0x31, 0x01, 0x02, 0x02, 0x44] + be32(DRV_BASE)
             + be32(len(driver)) + be32(zlib.crc32(driver) & 0xFFFFFFFF),
             [0x71, 0x01, 0x02, 0x02, 0x00], job_timeout=30)
    u.expect([0x31, 0x01, 0xFF, 0x02], [0x71, 0x01, 0xFF, 0x02, 0x00])
    log("    driver started, session armed")

    # ---- erase the exact slot span, download it back (erase ledger
    # contract; the anti-brick guard refuses the only valid slot -> the
    # erase NRC here would be 0x22, by firmware design)
    log("[%d] erasing slot %s 0x%X..0x%X..." % (pass_no, slot.upper(),
                                                slot_base, slot_end - 1))
    u.expect([0x31, 0x01, 0xFF, 0x00, 0x44] + be32(slot_base) + be32(slot_span),
             [0x71, 0x01, 0xFF, 0x00, 0x00], job_timeout=60)
    log("[%d] downloading slot %s span (%d bytes)..."
        % (pass_no, slot.upper(), slot_span))
    download(u, slot_base, span, "app slot %s" % slot.upper())

    # ---- verify, commit (FF01 appends the activation journal record
    # inside the Boot - the pending window covers the record write), reset
    log("[%d] checksum + dependency check..." % pass_no)
    u.expect([0x31, 0x01, 0x02, 0x02, 0x44] + be32(slot_base)
             + be32(slot_span) + be32(zlib.crc32(span) & 0xFFFFFFFF),
             [0x71, 0x01, 0x02, 0x02, 0x00], job_timeout=60)
    if not args.skip_dep:
        u.expect([0x31, 0x01, 0xFF, 0x01], [0x71, 0x01, 0xFF, 0x01, 0x00],
                 job_timeout=60)
    log("[%d] resetting (11 01) - Boot will CRC-validate slot %s and jump..."
        % (pass_no, slot.upper()))
    u.expect([0x11, 0x01], [0x51, 0x01])
    time.sleep(1.0)   # board reset + boot decision (OLED only on the jump path)


def main():
    ap = argparse.ArgumentParser(description="QSAR UDS flashing tester (A/B slots)")
    ap.add_argument("--interface", default="pcan", help="python-can interface")
    ap.add_argument("--channel", default="PCAN_USBBUS1")
    ap.add_argument("--bitrate", type=int, default=500000)
    ap.add_argument("--app-a", default="cmake/build/S32K144_QSAR_A.hex",
                    help="slot A artifact (.hex or .s19, patched)")
    ap.add_argument("--app-b", default="cmake/build/S32K144_QSAR_B.hex",
                    help="slot B artifact (.hex or .s19, patched)")
    ap.add_argument("--slot", default=None, choices=["a", "b"],
                    help="force the target slot instead of the 31 FF03 "
                         "firmware suggestion")
    ap.add_argument("--factory", action="store_true",
                    help="factory flow: flash BOTH slots in sequence (the "
                         "same run re-hands over after the first reset); "
                         "default is the OTA single-slot flow")
    ap.add_argument("--driver", default="cmake/build/S32K144_FlashDriver.bin")
    ap.add_argument("--skip-dep", action="store_true",
                    help="skip the 0xFF01 dependency routine")
    ap.add_argument("--stmin-ms", type=float, default=0.0,
                    help="tester-side pacing floor between consecutive frames "
                         "in ms (the advertised STmin is a minimum - pacing "
                         "slower is always legal)")
    ap.add_argument("--mode", default="auto", choices=["auto", "boot", "app"],
                    help="session entry: auto = probe 10 03 (App world vs Boot "
                         "world); boot = board parked in the Boot flashing "
                         "session; app = a running App must answer the handover")
    args = ap.parse_args()

    artifacts = {"a": args.app_a, "b": args.app_b}
    # pre-validate BOTH artifacts (a factory run needs them both anyway, and
    # an OTA run must fail before touching the bus if the target's artifact
    # is missing - the target comes from the board's 31 FF03, not from here)
    for s, path in artifacts.items():
        if not os.path.isfile(path):
            raise ValueError("slot %s artifact not found: %s" % (s.upper(), path))

    with open(args.driver, "rb") as f:
        driver = f.read()
    if not (DRV_MIN <= len(driver) <= DRV_MAX):
        raise ValueError("driver image size %d out of [%#x, %#x]"
                         % (len(driver), DRV_MIN, DRV_MAX))
    log("driver image: %d bytes" % len(driver))

    import can
    dll = prime_pcan_library()
    if dll:
        log("PCANBasic.dll (local fallback): %s" % dll)
    bus = can.Bus(interface=args.interface, channel=args.channel,
                  bitrate=args.bitrate)
    u = UdsTester(IsoTp(bus, min_stmin_s=args.stmin_ms / 1000.0))
    log("bus open: %s %s @ %d" % (args.interface, args.channel, args.bitrate))
    if args.stmin_ms > 0:
        log("tester pacing floor: %.1f ms between consecutive frames" % args.stmin_ms)

    try:
        if args.factory:
            log("FACTORY flow: flashing BOTH slots in one run")
            flash_one_slot(u, args, driver, artifacts, 1)
            # after the reset the freshly flashed App is running: re-enter
            # through the handover, 31 FF03 now names the other slot
            flash_one_slot(u, args, driver, artifacts, 2)
            log("DONE - factory flashing complete, both slots programmed "
                "(FC retries: %d)" % u.tp.fc_retry_count)
        else:
            flash_one_slot(u, args, driver, artifacts, 2)
            log("DONE - OTA slot flashed and released (FC retries: %d)"
                % u.tp.fc_retry_count)
    finally:
        bus.shutdown()


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        log("FAILED: %s" % exc)
        sys.exit(1)

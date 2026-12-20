# S32K144_QSAR Flashing Guide (UDS Reprogramming)

Operational reference for field-upgrading the application over CAN. The
overview lives in the README ([Boot & A/B Firmware Upgrade](../README.md#boot--ab-firmware-upgrade));
the memory layout in [Memory_Map.md](Memory_Map.md).

Everything below runs on **CAN0, 500 kbit/s classic, physical addressing
0x7E0 (tester) / 0x7E8 (ECU)**, classic ISO-TP. `0x36` messages are capped
at 4095 bytes incl. SID + block counter = 4093 data bytes per block.

## Session flow (three stages)

- **Stage 0 - security access**: two-stage unlock. The App (levels `27 01/02`,
  2-byte seed) gates the `10 02` handover, the Boot (levels `27 03/04`, 4-byte
  seed) gates the 31/34/36/37 flashing services; both answer NRC 0x33 while
  locked. The security state resets on every session change and across the
  App->Boot reset, so the Boot always re-authenticates. The seed/key algorithms
  are demo-grade (rotate-XOR constants in `App/src/uds_sec.c` /
  `Boot/src/boot_security.c`) - swap them for production; the generic state
  machine in `Uds.c` does not change.
- **Stage 1 - flash driver download**: `34/36/37` to `0x1FFF8800` (RAM, no
  erase, no flash backend needed), checksum `31 0202`, start `31 FF02` - the
  Boot validates the driver header (magic/version/imageSize + content CRC,
  `Common/FlashDriverInfo.h`) and binds its API table; only now do flash jobs
  work.
- **Stage 2 - slot programming**: `31 FF03` reports slot states + suggests the
  download target (invalid slot first, else the non-active one), `31 FF00`
  erases ONE slot (216KB), `34/36/37` downloads the whole slot span, `31 0202`
  checksums it, and `31 FF01` verifies metadata + whole-image CRC and COMMITs
  by appending a journal record to the status sector. `11 01` resets into the
  new App.

## Reference tester sequence

```
--- stage 0: security access (NRC 0x33 gates the App 10 02 handover and the Boot flashing services) ---
10 03                              -> 50 03                          (App world: extended session first)
27 01                              -> 67 01 <seed16>                 App requestSeed (2-byte seed)
27 02 <key16>                      -> 67 02                          key16 = ((seed<<3)|(seed>>13)) ^ 0x5A17
10 02                              -> no response                    App handover: needs the 27 unlock
                                                                      (7F 10 33 while locked); writes the
                                                                      handshake and resets, the Boot announces
                                                                      the 50 02 (blank ECU: 10 02 works right
                                                                      away in the parked Boot, which answers
                                                                      50 02 itself - entering the session is
                                                                      free, flashing is not)
27 03                              -> 67 03 <seed32>                 Boot requestSeed (4-byte seed): the reset
                                                                      killed the security state (ISO 14229
                                                                      per-session), re-authenticate here
27 04 <key32>                      -> 67 04                          key32 = ((seed<<7)|(seed>>25)) ^ 0x9E3779B9
--- stage 1: flash driver download (RAM path, no erase, no backend needed) ---
34 44 1FFF8800 <drvSize>           -> 74 20 0F FF                   <drvSize> = FlashDriver.bin size (patch_crc prints it)
36 01 .. 76 / 36 02 .. 76 / ...    77                               driver .bin blocks, header included, byte-exact
37                                 -> 77
31 01 0202 44 1FFF8800 <drvSize> <crc1>  78 -> 71 01 02 02 00        driver checksum (whole downloaded range)
31 01 FF02                         -> 71 01 FF02 00                 start flash driver: header + CRC validated,
                                                                    its API table bound - now flash jobs work
--- stage 2: pick the target slot + application download (executed by the downloaded driver) ---
31 01 FF03                         -> 71 01 FF03 <vA> <vB> <tA4> <tB4> <target>
                                                                    slot status (needs no driver):
                                                                    vA/vB = metadata valid flags,
                                                                    tA/tB = buildTime (BE, 0xFFFFFFFF
                                                                    when invalid), target = download
                                                                    slot (invalid slot first, else the
                                                                    non-active one; --slot overrides)
31 01 FF00 44 <slotBase> 00036000  -> 78 -> 71 01 FF00 00           erase ONE slot (216KB, 54 sectors;
                                                                    erasing the only metadata-valid
                                                                    slot answers NRC 0x22 - anti-brick)
34 44 <slotBase> 00036000          -> 74 20 0F FF                   (only after the erased range)
36 01 .. 76 / 36 02 .. 76 / ...    77                               App blocks, phrase-aligned writes
37                                 -> 77
31 01 0202 44 <slotBase> 00036000 <crc2>  78 -> 71 01 02 02 00       App checksum (whole erased range)
31 01 FF01                         -> 78 -> 71 01 FF01 00           metadata + whole-image CRC; on PASS
                                                                    the Boot commits the activation by
                                                                    appending a journal record to the
                                                                    status sector (0x78 covers it)
11 01                              -> 51 01, then reset -> boot picks the slot -> new App
```

## Notes

- 0x0202 checkMemory answers a result record (00 pass / 01 fail) instead of a NRC; transport and
  sequencing errors use NRCs (0x24 / 0x70 / 0x73 / 0x72).
- The suppress bit is not honored on 31/34/36/37 - the flashing services always answer.
- One `31 0202` per downloaded range; the sequence closes back to IDLE, ready for the next `34`.
- The flash driver download must start exactly at `0x1FFF8800` and needs no erase (RAM) and no
  backend; `<crc1>` covers the whole downloaded range, header included. `31 FF02` re-validates
  the header (magic/version/imageSize + content CRC behind the header) before binding - a failed
  start answers `7F 31 72` and consumes the download: re-download, then start again. Until a
  driver is started, `31 FF00` and the dependency check answer NRC 0x22 (conditions not correct).
- `31 FF00` requires the started flash driver; its range must be sector (4KB) aligned inside
  ONE A/B slot (216KB each, `Common/AppSlots.h`) and must not cover the only metadata-valid
  slot (anti-brick, NRC 0x22) - with both slots valid either one may be erased.
- `<crc>` values are plain CRC-32 (zlib-compatible) over the addressed range, computed by the
  tester from the file it downloads.
- During a 4KB-sector erase the CPU stalls on flash fetches (single-bank flash; the erase loop
  itself runs from SRAM_L), which delays CAN ISRs by tens of milliseconds - within the CanTp FC
  timeout, invisible to the tester.
- Wrong key -> 0x35, a key without a prior seed -> 0x24, the 3rd wrong key -> 0x36 plus a 10s
  delay (0x37 meanwhile), and every attempt requires a fresh seed; an already-unlocked ECU
  answers requestSeed with an all-zero seed.
- App DID services (22/2E) live in `App/src/uds_did.c` (the Boot answers 7F <sid> 11): the
  writable DIDs (F180 ECU version, F182 calibration data) are persisted to the external W25Q64
  (record at `0x00020000`, magic + CRC - see [Memory_Map.md](Memory_Map.md)); 2E answers 7F 2E 78
  while the record commits and 6E after the read-back verify, so a written value survives the
  reset.

## Failsafe design summary

- Power-safe activation journal: append-only 16-byte records in the status sector
  (`0x7F000`), a torn write can only kill its own record; the reset path is read-only.
- Whole-image CRC gate on every boot with one switch-slot retry (rollback to the
  previous version).
- Anti-brick erase guard: the only metadata-valid slot is never erased (NRC 0x22).
- Always-recoverable flashing session: with neither slot bootable the ECU parks in
  the UDS flashing session - a broken download self-heals into a programmable ECU.
- While the flashing session is up the board shows a 4-LED chase pattern
  (PTD16/15/1/0, 250 ms per step) - the OLED is reserved for the normal jump path,
  where its seconds-long I2c draw would stall the bus-responsive flashing session.

## PC-side flashing tool

The whole sequence above is automated by `tools/flash_app.py` (python-can based,
PEAK PCAN by default; other adapters via `--interface/--channel/--bitrate`),
wrapped by two one-click batches:

| Batch | Intended scene |
| ------------------------------ | ------------------------------------------------------------- |
| `tools\flash_app_from_boot.bat` | board parked in / expected to fall into the Boot flashing session |
| `tools\flash_app_running.bat` | App is running, upgrade via the handover |

Both batches run the same `--mode auto` flow and are functionally identical: the
tool probes `10 03` first and routes by itself. A running App answers `50 03`
(it requires the extended session before handing over - default -> programming
alone is NRC 0x24), is then unlocked via `27 01`/`27 02` (handover gate) and sent
`10 02`, which makes it reset silently while the Boot announces `50 02`. The tool
then unlocks the flashing services with `27 03`/`27 04` - the handover reset
cleared the security state, so the Boot always re-authenticates here (also after
the stale-session recovery re-entry). A parked Boot refuses `10 03` with NRC 0x12
and answers a plain `10 02` directly. The App world / Boot world probe repeats for
a few seconds, so a handover started while the App is still booting is tolerated.
A board answering 27 with NRC 0x11 (pre-security build) is flashed without
unlocking; 0x35/0x36/0x37 abort with the NRC name (wait 10s or re-power).

### Tool requirements (as validated on the reference setup)

| Component | Version |
| ----------------------------- | ------------------------------------------------------- |
| Python | 3.12 (anything 3.8+ should work) |
| python-can | 4.6.1 (`pip install python-can`, the only dependency) |
| PEAN PCAN driver setup | 5.1.5 (`PeakOemDrv.exe`): kernel driver `PCAN_USB` 5.1.5.20130 + user-mode `PCANBasic.dll` 5.x into System32 |
| Adapter | PEAK PCAN-USB (USB VID 0x0C72 PID 0x000C; PEAN-compatible clones work with the matching driver) |
| Bus | CAN0, 500 kbit/s classic, physical 0x7E0 / 0x7E8 |

### Behavior beyond sending the frames

- asks the board for the download target with `31 FF03` at session start (slot states +
  buildTimes + the firmware's suggestion; `--slot a|b` forces a choice) and rebuilds the
  full 221184-byte span of THAT slot from its patched `S32K144_QSAR_A/B` artifact
  (.hex or .s19, auto-detected; gaps filled 0xFF, `AppImageInfo` block at the slot tail
  included) - **self-checking magic/version/imageEnd/buildTime/metaCrc and the patched
  CRC against the reconstructed span before touching the bus**, the same validation
  `Boot_IsAppValid()` applies after the reset;
- `--factory` flashes BOTH slots in one run: after the first `11 01` the fresh App
  re-hands over (`10 03`/`10 02`) and `31 FF03` then names the other slot; without it
  the flow is the OTA single-slot upgrade;
- chunks the 0x36 messages to the advertised limit (4095 bytes incl. SID + counter = 4093 data
  bytes), honors FC block size / STmin, and rides out NRC 0x78 pendings with a per-wait window
  (1.5 s) wider than the ECU's 1 s pending-repeat period;
- resends a block whose flow control frame was lost on the bus (the ECU re-accepts a new
  first frame unconditionally, so the block self-heals);
- stale-session recovery: `34` refused with NRC 0x24 (armed driver left over from an
  interrupted run) triggers `11 01`, re-entry, and one full retry - the reset lands on the
  App if valid (hand over again) or the flashing session, both clean;
- prints every step and maps negative responses to NRC names for easy correlation with `Fl.c`.

# S32K144_QSAR Memory Map

512KB PFlash, 4KB sectors x128. Boot/App(A/B)/FlashDriver are built in one CMake
pass (`cmake/build.bat`); each target picks its own linker script. The App
compiles ONCE and links twice (thin per-slot shells that INCLUDE the shared
`app_sections.ld`).

## Flash

| Region | Range | Size | Sectors | Linker script |
|---|---|---|---|---|
| Boot | `0x00000000 – 0x0000FFFF` | 64KB | 0 – 15 | `S32K1xx_boot_flash.ld` |
| App slot A | `0x00010000 – 0x00045FFF` | 216KB | 16 – 69 | `S32K1xx_app_flash_A.ld` |
| App slot B | `0x00046000 – 0x0007BFFF` | 216KB | 70 – 123 | `S32K1xx_app_flash_B.ld` |
| Fls test / parameters | `0x0007C000 – 0x0007EFFF` | 12KB | 124 – 126 | (no code here; Fls access only) |
| Activation status | `0x0007F000 – 0x0007FFFF` | 4KB | 127 | (append-only A/B journal, `Common/AppSlots.h`) |

Notes:
- FCF (Flash Configuration Field) is read by hardware only at `0x400` → belongs to the Boot image.
- Each slot carries a complete App flash picture: vector table at the slot base (`0x10000` / `0x46000`, the Boot jump target; VTOR points to the RAM copy), `AppImageInfo` block at the slot tail (32B at `0x45FE0` / `0x7BFE0`).
- `AppImageInfo` v2 layout (`Common/AppImageInfo.h`): magic "APIM" + version (2) + imageEnd (= the slot's info address) + whole-image CRC over `[slotBase, slotInfoAddr)` + buildTime (git HEAD commit epoch, uint32 seconds) + metaCrc (CRC-32 over the block's first 20 bytes, protecting the block itself). `patch_crc.py app --slot a|b` patches imageEnd/crc32/buildTime/metaCrc post-build from link-time sentinels ("1END"/"PATC"/"TIME") - every `.o` compiles once for both slots.
- The activation status sector (`0x7F000`) holds an append-only journal of 16-byte records ("JRNL" magic + active slot + record CRC): the last record that passes validation names the activated slot; a torn write can only kill its own record; the sector is erased whole only when full. Writers: ONLY the Boot flashing session (`Fl.c` commits at `31 FF01` PASS). The reset path reads it never writes it. A lost journal degrades to the buildTime fallback, never to a brick.
- The Boot carries no flash backend: the downloadable RAM flash driver (own image, SRAM_L) does all erase/program work; its `.acfls_code_rom` AC storage lives inside that image. The `Fls_PBcfg.c` sector set covers all 128 sectors, so the driver can erase/program both slots and the status sector without MCAL changes.

## SRAM

| Region | Range | Size | Owner |
|---|---|---|---|
| SRAM_L (`m_data`) | `0x1FFF8000` + 32KB | 32KB | Boot session: vector RAM copy (0x1FFF8000, 1KB) / .data (to `0x1FFF8424`) / **downloaded flash driver image `0x1FFF8800 – 0x1FFFC7FF` (16KB, `S32K1xx_flash_driver.ld`)** / **Fls AC load slots `0x1FFFD000`/`0x1FFFD100`** (wiped between jobs); after the jump the App re-owns the region with its own layout |
| SRAM_U (`m_data_2`) | `0x20000000` + 28KB | 28KB | Boot flashing session: .bss / heap (unused) / alloc-free gap / stack; after the jump the App reuses the region with its own layout |
| Boot↔App handshake | top 32B of SRAM_U (noinit) | 32B | flashing request (App→Boot, `cmd=1`) and activated-slot record (Boot→App, `cmd=2`, `param0`=slot for the `RUN:A/B` OLED line), survives soft reset |

Notes:
- The flash driver area and AC slots are placed in SRAM_L on purpose: SRAM_L keeps its own RAM controller on S32K144, so driver code and the Fls AC spin loops stay fetchable while the flash bank is busy (SRAM_U accesses would stall).
- The driver area/AC slots never collide with the Boot: the Boot places no symbols in SRAM_L above its .data end, and the App re-initializes all RAM after the jump.
- Driver image contract (magic "FLDR", header layout, CRC/imageSize patch, API table reference at +0x20): `Common/FlashDriverInfo.h`.

## External flash (W25Q64, SPI)

8MB, 4KB sectors x2048. Driver: `Middleware/Hal/w25qxx.c` (RTOS-free); the
yielding App interface is `App/src/ext_flash.c` (erase waits yield 1ms per
status poll). Only the App touches this chip (RTOS task context).

| Sector | Range | Content |
|---|---|---|
| 0 | `0x00000000 – 0x0000FFFF` | unused/reserved |
| 1 | `0x00010000 – 0x0001FFFF` | W25Qxx validation area (debugger-driven `gW25qTestMode` harness in `ext_flash.c`) |
| 2 | `0x00020000 – 0x0002FFFF` | UDS writable-DID record (`App/src/uds_did.c`) |
| 3+ | — | unused/reserved |

DID record (32B at the sector start): magic "UDSD" + formatVersion + payloadLen
+ CRC-32 + payload = the writable-DID blob in table order (F180 ECU version 4B
+ F182 calibration data 16B). Every 2E commit erases + programs the sector and
verifies by read-back (the 2E answers 7F 2E 78 while the commit runs, final 6E
afterwards; 3 failed attempts -> NRC 0x72). A blank/foreign or CRC-bad record
keeps the compiled-in DID defaults - nothing is written on a fresh chip until
the first real 2E.

## Build artifacts

| Artifact | Linked at | Notes |
|---|---|---|
| `S32K144_QSAR_A.s19/.hex` | 0x10000 (slot A) | tail `AppImageInfo` block at 0x45FE0 (magic + version + imageEnd + whole-image CRC + buildTime + metaCrc, patched post-build by `cmake/scripts/patch_crc.py app --slot a`) |
| `S32K144_QSAR_B.s19/.hex` | 0x46000 (slot B) | same object set, info block at 0x7BFE0 (`--slot b`) |
| `S32K144_Boot.s19/.hex` | 0x0 (Boot, incl. FCF) | resident bootloader; no flash backend inside |
| `S32K144_FlashDriver.bin/.s19/.hex` | 0x1FFF8800 (SRAM_L, driver area) | downloadable flash driver; header crc32 + imageSize patched by `patch_crc.py`, mode `driver` (the tester downloads the `.bin`) |

## Upgrade flow (UDS on CAN0, Boot owns the flashing session, A/B slots)

App: `10 03` -> `50 03` -> `27 01` -> `27 02 <key>` (Security Access, levels 01/02, 2-byte seed; demo algorithm in `App/src/uds_sec.c`) -> `10 02` -> no response (NRC 0x33 while locked), App writes the handshake (`magic` + `cmd` + `param0` = raw subfunction byte, bit7 = suppress) and resets.
Boot: consumes the handshake -> restores the programming session -> sends `50 02` (unless the suppress bit was set).
No handshake: Boot picks a slot and validates it (see the reset decision below) -> jump when a slot boots, otherwise stay in the flashing session.

Reset decision (read-only, `Boot/src/boot.c` + `Common/AppSlots.h`):
1. journal valid AND its active slot's metadata valid -> that slot;
2. else the metadata-valid slot with the LARGER buildTime (tie -> A);
3. whole-image CRC over `[slotBase, slotInfoAddr)`; on failure ONE switch-slot retry with the other slot (rollback to the previous version);
4. nothing boots -> flashing session. Before the jump the Boot writes `BOOT_CMD_JUMP_TO_APP` + slot into the handshake; the App consumes it for the `RUN:A/B` line (fallback: its own linked info-block address names the slot).

Flashing session (ISO 14229 RIDs; the 31/34/36/37 gate is the Boot-side Security Access):

0. `27 03` -> `27 04 <key>` re-authenticates in the programming session (levels 03/04, 4-byte seed; demo algorithm in `Boot/src/boot_security.c`): the security state died with the App->Boot reset (ISO 14229 per-session security state). While locked, 31/34/36/37 answer NRC 0x33. Wrong key -> 0x35; 3rd failure -> 0x36 + 10s delay (0x37 meanwhile); a key without a prior seed -> 0x24.
1. `31 FF03` readSlotStatus (no driver needed, pure metadata reads): `71 01 FF03 <validA> <validB> <buildTimeA BE4> <buildTimeB BE4> <target>`; invalid slots report buildTime `0xFFFFFFFF`. Target rule (`Fl_TargetSlot`): a metadata-invalid slot wins; both valid -> the journal-NON-ACTIVE slot (rollback copy stays); no journal -> the OLDER build; ties -> A.
2. `34 44 1FFF8800 <size>` downloads the RAM flash driver (plain memcpy into SRAM_L, no erase, no flash backend involved; `36/37` blocks, `74` advertises 4095-byte transport messages = 4093 data bytes after SID + block counter).
3. `31 0202` checksums the downloaded driver range (chunked CRC-32, 0x78 pending) -> `71 01 0202 <00/01>`.
4. `31 FF02` startFlashDriver: validates the header (magic/version/imageSize) + content CRC behind the header, binds the driver's API table and initializes it -> `71 01 FF02 00`. A failed start answers `7F 31 72` and consumes the download (re-download required). Until a driver is started, `31 FF00` and `31 FF01` answer NRC 0x22.
5. `31 FF00 44 <addr><len>` erases ONE A/B slot (sector aligned, no cross-slot spans, NRC 0x31 otherwise) through the downloaded driver (0x78 pending). Anti-brick: erasing the ONLY metadata-valid slot answers NRC 0x22. The range becomes the ledger; `34` must match an erased ledger entry exactly (NRC 0x70 otherwise).
6. `34/36/37` download the slot image; 0x36 payloads are phrase-aligned through a carry buffer (partial phrase rides along, `37` flushes it FF-padded). Wrong block counter -> NRC 0x73, download scrapped; incomplete transfer -> silent reset, still 0x77.
7. `31 0202` checksums the received bytes (chunked CRC-32, 0x78 pending) -> `71 01 0202 <00 pass/01 fail>`.
8. `31 FF01` dependency check: segment programmed + checksummed, full metadata validity (`AppSlots_MetaValid`: magic + version + imageEnd + metaCrc), whole-image CRC matches -> COMMIT: the Boot appends the activation journal record (active = the download slot) to the status sector through the driver (0x78 pending covers the write; full sector is erased whole first), THEN answers `71 01 FF01 <00/01>`. A journal write failure answers 01 (fail) - the image is fine but the Boot would fall back to the buildTime heuristic.
9. `11 01` -> reset -> Boot runs the reset decision -> jump. A failed download always re-enters the flashing session; the untouched slot keeps its bootable image.

Tester flows (`tools/flash_app.py`): OTA = one slot per run (`31 FF03` decides, `--slot a|b` overrides; the target alternates between runs). Factory = `--factory`: both slots in one run - after the first `11 01` the fresh App re-hands over and `31 FF03` names the other slot.

Session split (runtime role in the shared Uds module, one Middleware_lib for both images): App supports default/programming/extended (default->programming alone is NRC 0x24, go through extended); Boot supports default/programming only and answers its own `10 02` with `50 02`. The flashing services (31/34/36/37) exist only in the programming session; the suppress bit is not honored there.
Security Access (27) runs in the extended (App levels 01/02) and programming (Boot levels 03/04) sessions; the generic seed/key state machine lives in the shared Uds module, only the algorithms are image-owned (`Uds_SecurityConfigType` registration). The lock resets on every session change (10 xx, P3 timeout) and across the App->Boot reset - each image authenticates its own gate. The DID services (22/2E) are App-only (handlers registered by `App/src/uds_did.c` together with the W25Q64 backing store); the Boot answers 7F <sid> 11.

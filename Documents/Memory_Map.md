# S32K144_QSAR Memory Map

512KB PFlash, 4KB sectors x128. Boot/App/FlashDriver are built in one CMake
pass (`cmake/build.bat`); each target picks its own linker script.

## Flash

| Region | Range | Size | Sectors | Linker script |
|---|---|---|---|---|
| Boot | `0x00000000 – 0x0000FFFF` | 64KB | 0 – 15 | `S32K1xx_boot_flash.ld` |
| App | `0x00010000 – 0x0007BFFF` | 432KB | 16 – 123 | `S32K1xx_app_flash.ld` |
| Fls test / parameters | `0x0007C000 – 0x0007FFFF` | 16KB | 124 – 127 | (no code here; Fls access only) |

Notes:
- FCF (Flash Configuration Field) is read by hardware only at `0x400` → belongs to the Boot image.
- App vector table is fixed at `0x10000` (Boot jump target); VTOR points to the RAM copy.
- App tail `AppImageInfo` block at `0x7BFE0` (32B): magic "APIM" + version + whole-image CRC; validated by Boot before every jump.
- The Boot carries no flash backend: the downloadable RAM flash driver (own image, SRAM_L) does all erase/program work; its `.acfls_code_rom` AC storage lives inside that image.

## SRAM

| Region | Range | Size | Owner |
|---|---|---|---|
| SRAM_L (`m_data`) | `0x1FFF8000` + 32KB | 32KB | Boot session: vector RAM copy (0x1FFF8000, 1KB) / .data (to `0x1FFF8424`) / **downloaded flash driver image `0x1FFF8800 – 0x1FFFC7FF` (16KB, `S32K1xx_flash_driver.ld`)** / **Fls AC load slots `0x1FFFD000`/`0x1FFFD100`** (wiped between jobs); after the jump the App re-owns the region with its own layout |
| SRAM_U (`m_data_2`) | `0x20000000` + 28KB | 28KB | Boot flashing session: .bss / heap (unused) / alloc-free gap / stack; after the jump the App reuses the region with its own layout |
| Boot↔App handshake | top 32B of SRAM_U (noinit) | 32B | flashing request flag, survives soft reset |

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
| `S32K144_QSAR.s19/.hex` | 0x10000 (App) | tail `AppImageInfo` block at 0x7BFE0 (magic + whole-image CRC, patched post-build by `cmake/scripts/patch_crc.py`, mode `app`) |
| `S32K144_Boot.s19/.hex` | 0x0 (Boot, incl. FCF) | resident bootloader; no flash backend inside |
| `S32K144_FlashDriver.bin/.s19/.hex` | 0x1FFF8800 (SRAM_L, driver area) | downloadable flash driver; header crc32 + imageSize patched by `patch_crc.py`, mode `driver` (the tester downloads the `.bin`) |

## Upgrade flow (UDS on CAN0, Boot owns the flashing session)

App: `10 03` -> `50 03` -> `27 01` -> `27 02 <key>` (Security Access, levels 01/02, 2-byte seed; demo algorithm in `App/src/uds_sec.c`) -> `10 02` -> no response (NRC 0x33 while locked), App writes the handshake (`magic` + `cmd` + `param0` = raw subfunction byte, bit7 = suppress) and resets.
Boot: consumes the handshake -> restores the programming session -> sends `50 02` (unless the suppress bit was set).
No handshake: Boot validates the App (`AppImageInfo` magic + CRC-32 over `[0x10000, 0x7BFE0)`) -> jump when valid, otherwise stay in the flashing session.

Flashing session (ISO 14229 RIDs; the 31/34/36/37 gate is the Boot-side Security Access):

0. `27 03` -> `27 04 <key>` re-authenticates in the programming session (levels 03/04, 4-byte seed; demo algorithm in `Boot/src/boot_security.c`): the security state died with the App->Boot reset (ISO 14229 per-session security state). While locked, 31/34/36/37 answer NRC 0x33. Wrong key -> 0x35; 3rd failure -> 0x36 + 10s delay (0x37 meanwhile); a key without a prior seed -> 0x24.
1. `34 44 1FFF8800 <size>` downloads the RAM flash driver (plain memcpy into SRAM_L, no erase, no flash backend involved; `36/37` blocks, `74` advertises 4095-byte transport messages = 4093 data bytes after SID + block counter).
2. `31 0202` checksums the downloaded driver range (chunked CRC-32, 0x78 pending) -> `71 01 0202 <00/01>`.
3. `31 FF02` startFlashDriver: validates the header (magic/version/imageSize) + content CRC behind the header, binds the driver's API table and initializes it -> `71 01 FF02 00`. A failed start answers `7F 31 72` and consumes the download (re-download required). Until a driver is started, `31 FF00` and `31 FF01` answer NRC 0x22.
4. `31 FF00 44 <addr><len>` erases the App region through the downloaded driver (0x78 pending, sector aligned). The range becomes the ledger; `34` must match an erased ledger entry exactly (NRC 0x70 otherwise).
5. `34/36/37` download the App image; 0x36 payloads are phrase-aligned through a carry buffer (partial phrase rides along, `37` flushes it FF-padded). Wrong block counter -> NRC 0x73, download scrapped; incomplete transfer -> silent reset, still 0x77.
6. `31 0202` checksums the received bytes (chunked CRC-32, 0x78 pending) -> `71 01 0202 <00 pass/01 fail>`.
7. `31 FF01` dependency check: segment programmed + checksummed, metadata valid, whole-image CRC matches -> `71 01 FF01 <00/01>`.
8. `11 01` -> reset -> Boot re-validates the App -> jump. A failed download always re-enters the flashing session (no persistent valid flag to corrupt).

Session split (runtime role in the shared Uds module, one Middleware_lib for both images): App supports default/programming/extended (default->programming alone is NRC 0x24, go through extended); Boot supports default/programming only and answers its own `10 02` with `50 02`. The flashing services (31/34/36/37) exist only in the programming session; the suppress bit is not honored there.
Security Access (27) runs in the extended (App levels 01/02) and programming (Boot levels 03/04) sessions; the generic seed/key state machine lives in the shared Uds module, only the algorithms are image-owned (`Uds_SecurityConfigType` registration). The lock resets on every session change (10 xx, P3 timeout) and across the App->Boot reset - each image authenticates its own gate. The DID services (22/2E) are App-only (handlers registered by `App/src/uds_did.c` together with the W25Q64 backing store); the Boot answers 7F <sid> 11.

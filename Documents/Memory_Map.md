# S32K144_QSAR Memory Map

512KB PFlash, 4KB sectors x128. Boot/App(A/B)/FlashDriver are built in one CMake
pass (`cmake/build.bat`); each target picks its own linker script. The App
compiles ONCE and links twice (thin per-slot shells that INCLUDE the shared
`app_sections.ld`).

## Flash

| Region | Range | Sectors | Linker script |
|---|---|---|---|
| Boot | `0x00000000 – 0x0000FFFF` | 0 – 15 | `S32K1xx_boot_flash.ld` |
| App slot A | `0x00010000 – 0x00045FFF` | 16 – 69 | `S32K1xx_app_flash_A.ld` |
| App slot B | `0x00046000 – 0x0007BFFF` | 70 – 123 | `S32K1xx_app_flash_B.ld` |
| Activation status | `0x0007F000 – 0x0007FFFF` | 127 | (append-only A/B journal, `Common/AppSlots.h`) |

Notes:
- FCF (Flash Configuration Field) is read by hardware only at `0x400` → belongs to the Boot image.
- Each slot carries a complete App flash picture: vector table at the slot base (`0x10000` / `0x46000`, the Boot jump target; VTOR points to the RAM copy), `AppImageInfo` block at the slot tail (32B at `0x45FE0` / `0x7BFE0`).
- `AppImageInfo` v2 layout (`Common/AppImageInfo.h`): magic "APIM" + version (2) + imageEnd (= the slot's info address) + whole-image CRC over `[slotBase, slotInfoAddr)` + buildTime (git HEAD commit epoch, uint32 seconds) + metaCrc (CRC-32 over the block's first 20 bytes, protecting the block itself). `patch_crc.py app --slot a|b` patches imageEnd/crc32/buildTime/metaCrc post-build from link-time sentinels ("1END"/"PATC"/"TIME") - every `.o` compiles once for both slots.
- The activation status sector (`0x7F000`) holds an append-only journal of 16-byte records ("JRNL" magic + active slot + record CRC): the last record that passes validation names the activated slot; a torn write can only kill its own record; the sector is erased whole only when full. Writers: ONLY the Boot (`Boot/src/Fl.c`), always through the RAM flash driver. The reset path reads it never writes it. The sector is never part of a build artifact (runtime journal - flashing one slot must not wipe the A/B bookkeeping).
- The Boot carries no flash backend: the downloadable RAM flash driver (own image, SRAM_L) does all erase/program work; its `.acfls_code_rom` AC storage lives inside that image. The `Fls_PBcfg.c` sector set covers all 128 sectors, so the driver can reach both slots and the status sector without MCAL changes.

## SRAM

SRAM_L `0x1FFF8000 – 0x1FFFFFFF` (`m_data`) and SRAM_U `0x20000000 – 0x20006FFF`
(`m_data_2`). Both regions are re-initialized after the Boot→App jump; the
placements below are the linker-script-defined sections.

**App (after the jump):**

| Section | Placement | Content |
|---|---|---|
| vector RAM copy | `0x1FFF8000` (SRAM_L) | App vector table, VTOR target after the jump |
| `.data` (SRAM_L) | from `0x1FFF8400` | flash-initialized data |
| `.bss_sram_l` | from `0x1FFF844C` up | explicit SRAM_L placements (`__attribute__((section(".bss_sram_l")))`) |
| `.bss` / `.heap` / `.stack` (SRAM_U) | from `0x20000000` | default sections |
| `.handshake` | top of SRAM_U (noinit) | Boot↔App handshake, survives soft reset |

**Boot (own session):**

| Section | Placement | Content |
|---|---|---|
| vector RAM copy | `0x1FFF8000` (SRAM_L) | Boot vector table |
| `.data` (SRAM_L) | after the vector copy | flash-initialized data |
| flash driver image | `0x1FFF8800 – 0x1FFFC7FF` (`S32K1xx_flash_driver.ld`) | downloadable RAM flash driver |
| Fls AC load slots | `0x1FFFD000` / `0x1FFFD100` | Fls AC routines, wiped between jobs |
| `.bss` / `.heap` / `.stack` (SRAM_U) | from `0x20000000` | Boot flashing-session layout |

Notes:
- `.bss_sram_l` exists because SRAM_U `.bss` space is tight; SRAM_L keeps its own RAM controller on S32K144, so driver code and the Fls AC spin loops stay fetchable while the flash bank is busy (SRAM_U accesses would stall).
- The driver area/AC slots never collide with the Boot: the Boot places no symbols in SRAM_L above its `.data` end, and the App re-initializes all RAM after the jump.
- Driver image contract (magic "FLDR", header layout, CRC/imageSize patch, API table reference at +0x20): `Common/FlashDriverInfo.h`.

## External flash (W25Q64, SPI)

8MB, 4KB sectors x2048. Driver: `Middleware/Hal/w25qxx.c` (RTOS-free); the
yielding App interface is `App/src/ext_flash.c`. Only the App touches this
chip (RTOS task context).

| Sector | Range | Content |
|---|---|---|
| 0 | `0x00000000 – 0x0000FFFF` | unused/reserved |
| 1 | `0x00010000 – 0x0001FFFF` | W25Qxx validation area (debugger-driven `gW25qTestMode` harness in `ext_flash.c`) |
| 2 | `0x00020000 – 0x0002FFFF` | UDS writable-DID record (`App/src/uds_did.c`) |
| 3+ | — | unused/reserved |

DID record (32B at the sector start): magic "UDSD" + formatVersion + payloadLen
+ CRC-32 + payload = the writable-DID blob in table order (F180 ECU version 4B
+ F182 calibration data 16B). Every 2E commit erases + programs the sector and
verifies by read-back. A blank/foreign or CRC-bad record keeps the
compiled-in DID defaults - nothing is written on a fresh chip until the first
real 2E.

## Build artifacts

| Artifact | Linked at | Notes |
|---|---|---|
| `S32K144_QSAR_A.s19/.hex` | 0x10000 (slot A) | tail `AppImageInfo` block at 0x45FE0 (patched post-build by `cmake/scripts/patch_crc.py app --slot a`) |
| `S32K144_QSAR_B.s19/.hex` | 0x46000 (slot B) | same object set, info block at 0x7BFE0 (`--slot b`) |
| `S32K144_Boot.s19/.hex` | 0x0 (Boot, incl. FCF) | resident bootloader; no flash backend inside |
| `S32K144_FlashDriver.bin/.s19/.hex` | 0x1FFF8800 (SRAM_L, driver area) | downloadable flash driver; header crc32 + imageSize patched by `patch_crc.py`, mode `driver` |

Each App/Boot artifact covers exactly its own flash region - the activation
status sector (`0x7F000`) is intentionally not in any artifact (runtime
journal, see above).

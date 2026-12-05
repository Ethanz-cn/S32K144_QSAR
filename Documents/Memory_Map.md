# S32K144_QSAR Memory Map

512KB PFlash, 4KB sectors x128. Boot/App built in one CMake tree (`-DBOOT_BUILD=ON` switches linker script).

## Flash

| Region | Range | Size | Sectors | Linker script |
|---|---|---|---|---|
| Boot | `0x00000000 – 0x0000FFFF` | 64KB | 0 – 15 | `S32K1xx_boot_flash.ld` |
| App | `0x00010000 – 0x0007BFFF` | 432KB | 16 – 123 | `S32K1xx_app_flash.ld` (current default) |
| Fls test / parameters | `0x0007C000 – 0x0007FFFF` | 16KB | 124 – 127 | (no code here; Fls access only) |

Notes:
- FCF (Flash Configuration Field) is read by hardware only at `0x400` → belongs to the Boot image.
- App vector table is fixed at `0x10000` (Boot jump target); VTOR points to the RAM copy.
- Fls erase/program validation lives in the Boot image.

## SRAM

| Region | Range | Size | Owner |
|---|---|---|---|
| Flash driver execution area | `0x20000000 – 0x20001FFF` | 8KB | Boot flashing session only (NOLOAD reserve in boot ld) |
| SRAM_L (`m_data`) | `0x1FFF8000` + 32KB | 32KB | vector RAM copy / .data / .bss_sram_l |
| SRAM_U rest | `0x20002000` + 20KB | 20KB | .bss / heap / stack |
| Boot↔App handshake | top 32B of SRAM_U (noinit) | 32B | flashing request flag, survives soft reset |

## Build artifacts

| Artifact | Linked at |
|---|---|
| `S32K144_QSAR.s19/.hex` | 0x10000 (App) |
| `S32K144_Boot.s19/.hex` | 0x0 (Boot, incl. FCF) |
| `S32K144_FlsDriver.s19/.hex` | 0x20000000 (RAM, uploaded by tester via UDS 34/36) |

## Upgrade flow (UDS on CAN0, Boot owns the flashing session)

App: `10 03` → `50 03` → `10 02` → no response, App writes the handshake (`magic` + `cmd` + `param0` = raw subfunction byte, bit7 = suppress) and resets.
Boot: consumes the handshake → restores the programming session → sends `50 02` (unless the suppress bit was set) → 34/36/37 download flash driver to `0x20000000` → validate + start driver → 34/36/37 download App image → CRC check → reset → jump to App.

Session split (runtime role in the shared Uds module, one Middleware_lib for both images): App supports default/programming/extended (default→programming alone is NRC 0x24, go through extended); Boot supports default/programming only and answers its own `10 02` with `50 02`.

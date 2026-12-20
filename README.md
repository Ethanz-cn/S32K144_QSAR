# S32K144_QSAR

This project implements a cute software architecture (QSAR) for S32K144 automotive ECU: a layered design with reference to AUTOSAR standards, decoupled from the official S32DS IDE compilation workflow, and featuring easy maintenance and simple integration.

On top of the framework, a resident bare-metal Bootloader brings A/B dual-slot firmware upgrade: it picks and validates one of the two application slots on every reset and reprograms them over CAN via UDS (ISO 14229), so a failed update always rolls back or self-recovers into a programmable ECU (see [Boot & A/B Firmware Upgrade](#boot--ab-firmware-upgrade)).

## Software Version List

| Component          | Version                                    |
| ------------------ | ------------------------------------------ |
| EB tresos Studio   | 24.0.1                                     |
| AUTOSAR MCAL       | AUTOSAR 4.3.1 (S32K1XX_MCAL_4.3_RTM_1.0.5) |
| Compiler Toolchain | GCC ARM v6.3 (S32DS ARM v2.2)              |
| Real-Time OS       | FreeRTOS 202604.00 LTS                     |
| CMake              | 4.3.4                                      |
| Ninja              | 1.13.2                                     |
| PC Flashing Tool   | Python 3.12 / python-can 4.6.1 / PCAN-Basic driver 5.1.5 |

## Project File Structure

Project file structure is corresponding to the software architecture.

```
 S32K144_QSAR/ #Root 
 ├──App/ #Application (business logic + ASW scheduling entry points)
     └──inc/ #app_cycle.h: ASW cyclic entry points (RTOS_CyclicTasks table)
     └──src/ #app_cycle.c implementations + main.c (table assembly); uds_sec/uds_did/ext_flash
     └──Integration/ #J1939 integration: J1939_Stack glue (CanIf, CAN1)
         └──J1939/ #Open-SAE-J1939 open source stack (MIT), see Reference
     └──CMakeLists.txt 
 ├──Boot/ #Bootloader (bare-metal: no RTOS, no App; picks & validates an A/B slot, hosts the UDS flashing server)
     └──src/ #boot.c (reset decision), Fl.c (flash-download state machine), boot_mcal.c, boot_security.c
     └──FlashDriver/ #Downloadable RAM flash driver, own CMake target linked into SRAM_L
     └──CMakeLists.txt 
 ├──Common/ #Cross-image contracts shared by Boot & App (AppSlots, AppImageInfo, Boot_Handshake, Crc32)
 ├──Mcal/ #Microcontroller Abstraction Layer
     └──Mcal_Cfg/ #EB Tresos raw configuration files (*.xdm) & auto-generated MCAL code output 
     └──Mcal_Modules/ #Original MCAL source, which is not provided in the remote repository 
     └──Stub_SchM.c #AUTOSAR SchM stub for MCAL compile
     └──CMakeLists.txt 
 ├──Middleware/ #Intermediate Layer between App and low-level MCAL drivers
     └──api/ #Public application-oriented header files (api.h = one-include facade)
     └──Cal/ #Communication Abstraction Layer (Manual_CanIf)
     └──Csl/ #Communication Service Layer (CanTp, Uds, Flex_Can)
     └──Hal/ #Hardware Abstraction Layer (oled, w25qxx, Hal core/IRQ)
     └──CMakeLists.txt 
 ├──Platform/ #Platform files provided from S32DS 
     └──devices/ 
     └──Linker_Files/ #One linker script per image: Boot / App slot A / App slot B / RAM flash driver
     └──nvic/ 
     └──Startup_Code/ 
     └──CMakeLists.txt 
 ├──Rtos/ #Real-Time Operation System (FreeRTOS adopted)
     └──CyclicTasks/ #periodic task skeleton: 1/5/10/50/100ms threads calling the ASW entries via callback table
     └──CMakeLists.txt
 ├──cmake/ #Compilation manner used by Cmake & Ninja
     └──build.bat / clean&build.bat
     └──CMakeLists.txt #build all four images in one pass (App A/B, Boot, RAM flash driver)
     └──gcc_arm_eabi_toolchain.cmake
     └──scripts/patch_crc.py #post-build patcher: App slot metadata + flash-driver header
 ├──Documents/ #Memory_Map.md, Flashing_Guide.md, QSAR architecture diagram & reference for S32K144 
 ├──tests/ #x86 host test suite (Uds/CanTp/Fl/AppSlots logic with stubbed Can/Mcu/Oled, no MCAL needed)
     └──CMakeLists.txt 
 ├──tools/ #PC-side tooling: UDS flashing tester (tools/flash_app.py, python-can) + one-click batches
 ├──.github/ #GitHub Actions CI (x86 host tests)
 ├──legacy_makefile_build/ #Compilation manner used in the Makefile (Make a backup copy here, and no longer used in this project)
```

## Software Architecture

This layered software architecture runs on the S32K144 microcontroller. All modules adopt a one-way downward dependency to decouple the software logic from the underlying hardware; each layer is compiled into its own static library and is consumed only through its public headers.

![alt text](Documents/QSAR.png)

| Layer | Location | Depends on | Responsibility |
| ------------------ | ---------------- | ---------- | ------------------------------------------------------------ |
| Application        | `App/`           | Middleware, RTOS | Business logic in the ASW scheduling entry points (`App/src/app_cycle.c`): thin init/run functions handed to the `RTOS_CyclicTasks` callback table (assembled in `main.c`); hosts the J1939 integration (`App/Integration/`: CanIf glue + Open-SAE-J1939 stack) serviced from its 10ms entry |
| Middleware         | `Middleware/`    | MCAL | Communication Service Layer (CanTp, Uds, Flex_Can) invokes the Communication Abstraction Layer (Manual_CanIf) for communication logic; these and the Hardware Abstraction Layer (oled, w25qxx) expose unified public APIs via `Middleware/api/api.h`, the application's single-include facade |
| MCAL               | `Mcal/`          | Platform | AUTOSAR 4.3.1 MCAL drivers accessing the peripheral hardware, configured & generated by EB tresos Studio (`Stub_SchM.c` supplies the AUTOSAR SchM for compilation) |
| RTOS               | `Rtos/`          | MCAL | FreeRTOS kernel; the `CyclicTasks/` skeleton obtains the system clock from the MCAL, creates the 1/5/10/50/100ms cyclic threads and calls only the App entry points through the callback table - no upward static dependency |
| Platform           | `Platform/`      | - | S32DS startup code, NVIC mapping, one linker script per image |
| Common             | `Common/`        | - (used by Boot & App) | Cross-image contracts: A/B slot metadata (`AppSlots.h`/`AppImageInfo.h`), SRAM handshake (`Boot_Handshake.h`), flash-driver header (`FlashDriverInfo.h`), CRC-32 - both images include the same definitions, so they always interpret the A/B metadata identically |

### Integrating on QSAR

The framework is built for integration: adding functionality means adding to one layer, not touching the others.

- **Business logic** goes into the ASW entries in `App/src/app_cycle.c` - one `Init`/`Run` pair per period (1/5/10/50/100 ms); entries may call Middleware services directly.
- **A new middleware module**: add sources under `Middleware/Csl|Cal|Hal/src/` (CMake globs them automatically) and expose its public header through `Middleware/api/api.h`, the application's single-include facade. Calls point downward only.
- **A new peripheral**: configure it in EB tresos (`Mcal/Mcal_Cfg/*.xdm`), regenerate and rebuild - wrap access for the App behind a Hal/Csl API.
- **Pure-logic modules** (protocol/state machines, e.g. `Uds.c`, `CanTp.c`, `Fl.c`) keep their hardware boundary behind stub-able interfaces, so the same sources run on x86 in the host test suite - see [Host Tests & CI](#host-tests--ci).

Worked example - the J1939 integration: the Open-SAE-J1939 stack was dropped into `App/Integration/J1939/` as-is (MIT), a thin glue layer maps it onto the project's CanIf/Flex_Can services, and the App services it from its 10 ms entry - zero changes to Middleware or MCAL.

## Boot & A/B Firmware Upgrade

The application is field-upgradable over CAN. A resident bare-metal **Bootloader** (`Boot/`, linked at `0x00000000`) owns the reset decision and the UDS flashing server; all erase/program work is done by a **RAM flash driver** (`0x1FFF8800` SRAM_L) that every programming session downloads fresh - the Boot itself carries no flash backend. The Boot reuses the QSAR building blocks as static libraries (MCAL, Uds/CanTp/CanIf), while its own MCAL slice (`Boot/src/boot_mcal.c`) keeps App-only peripherals out of the boot link.

PFlash partition (4KB sectors x 128; full map in `Documents/Memory_Map.md`):

| Region | Range | Content |
| ------------------ | -------------------------- | ------------------------------------------------------------ |
| Boot | `0x00000000 - 0x0000FFFF` | Resident bootloader (incl. the FCF at `0x400`) |
| App slot A | `0x00010000 - 0x00045FFF` | Complete App picture: vector table at the base, `AppImageInfo` metadata at the tail |
| App slot B | `0x00046000 - 0x0007BFFF` | Identical layout to slot A |
| Activation status | `0x0007F000 - 0x0007FFFF` | Append-only A/B journal (power-safe; runtime area, in no build artifact) |

One `cmake/build.bat` pass produces **four images**:

| Image | Linked at | Content |
| ------------------ | -------- | ------------------------------------------ |
| `S32K144_QSAR_A.*` | `0x00010000` | Application, slot A (compiled once, linked twice; slot-tail CRC/buildTime metadata patched by `cmake/scripts/patch_crc.py`) |
| `S32K144_QSAR_B.*` | `0x00046000` | Application, slot B (identical object set, per-slot metadata) |
| `S32K144_Boot.*` | `0x00000000` | Bootloader (picks an A/B slot, validates, jumps; hosts the UDS flashing server) |
| `S32K144_FlashDriver.bin` | `0x1FFF8800` (SRAM_L) | Downloadable RAM flash driver, started by routine `31 FF02` each session |

**Boot behavior on every reset** (read-only; journal first, then fallback): the last valid journal record names the activated slot, otherwise the metadata-valid slot with the larger `buildTime` wins; a whole-image CRC gates the jump and a failure retries ONCE with the other slot (rollback to the previous version); neither slot valid -> park in the UDS flashing session, so a broken download always self-recovers into a programmable ECU. The chosen slot is passed to the App through the SRAM handshake and shown as its `RUN:A/B` OLED line.

**Upgrade flow**: two-stage Security Access (App levels 01/02 gate the `10 02` handover, Boot levels 03/04 gate the flashing services), then flash-driver download (`34/36/37` + `31 FF02`), slot erase (`31 FF00`, anti-brick guarded), App download and `31 FF01` verify-and-commit. The complete byte-level tester sequence, NRC notes, failsafe details and the PC tool usage are in [Documents/Flashing_Guide.md](Documents/Flashing_Guide.md).

## Building Environment

Two compilation manners are provided in this project: the primary **CMake & Ninja** build system and a legacy  **Makefile build**  solution.

The  **CMake & Ninja**  workflow is the official, maintained compilation method for the master branch. Users only need to double-click `build.bat` or `clean&build.bat` inside the `cmake/` directory to complete the full build process automatically. Each software module is compiled separately into static library `.a` files, which are linked to the final firmware outputs: `.elf`, `.hex`, `.s19` and `.map`. One pass produces the four images listed above (App links once, twice).

The  **Makefile build**  workflow in the `legacy_makefile_build/` directory only serves as a historical backup copy and is no longer used for routine compilation.

## Host Tests & CI

The Middleware communication services and the Boot flash-download state machine - `Uds.c`, `CanTp.c`, the CanIf glue, `Boot/src/Fl.c`, `Common/Crc32.c` and the A/B slot/journal logic - are verified on **x86**: `tests/` compiles them with any host gcc and runs them against stubbed CAN/MCU/OLED boundaries - no hardware and no MCAL sources involved. GitHub Actions runs the suite on every push and pull request (`.github/workflows/ci.yml`).

Local run:

```
cmake -S tests -B tests/build -G Ninja
cmake --build tests/build
./tests/build/host_tests
```

Firmware stays compiled locally with the S32DS arm-gcc toolchain (`cmake/build.bat`), which is the authoritative compiler; CI does not build the firmware images.

## Debugging Environment

- Debug Hardware: SEGGER J-Link Probe
- Debug Software: SEGGER Ozone GUI Debugger

## Reference and Copyright

- Reference for **CMake & Ninja** build system comes from author: https://gitee.com/qq353838430
- Reference for  **Makefile build**  solution comes from  _PlatformIntegration_TS_T40D2M10I1R0_  provided by  _S32K1XX_MCAL_4.3_RTM_1.0.1_  (no demo suppied after this version).
- The MCAL original source code under `Mcal/Mcal_Modules/` is supplied by NXP. It is not uploaded to the repository due to copyright restrictions.
- The J1939 protocol stack under `App/Integration/J1939/` is based on [Open-SAE-J1939](https://github.com/DanielMartensson/Open-SAE-J1939) by Daniel Mårtensson (MIT license, included in `App/Integration/J1939/LICENSE`); the platform glue (`INTERNAL_CALLBACK`) and persistence stubs were adapted for this project.

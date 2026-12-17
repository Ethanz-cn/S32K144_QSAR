# S32K144_QSAR

This project implements a cute software architecture (QSAR) for S32K144 automotive ECU, decoupled from the official S32DS IDE compilation workflow. Designed with reference to AUTOSAR standards, QSAR features easy maintenance, layered design and simple integration.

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

## Software Architecture

This layered software architecture runs on the S32K144 microcontroller. All modules adopt a one-way downward dependency to decouple the software logic from the underlying hardware.

1. **Application** implements business logic and the ASW scheduling entry points (`App/src/app_cycle.c`): thin init/run functions handed to the RTOS periodic skeleton via the `RTOS_CyclicTasks` callback table (assembled in `main.c`). It calls **Middleware** services directly, and hosts the **J1939 integration** (`App/Integration/`: the CanIf glue + the Open-SAE-J1939 stack) serviced from its 10ms entry. **Middleware** encapsulates **Communication Service Layer**, **Communication Abstraction Layer** and **Hardware Abstraction Layer** with unified public APIs.

2. Within **Middleware**, **Communication Service Layer** invokes **Communication Abstraction Layer** for communication logic processing.

3. **Communication Abstraction Layer** and **Hardware Abstraction Layer** depend on low‑level **MCAL** drivers to access peripheral hardware.

4. **RTOS** obtains the system clock from the **MCAL** to implement task scheduling; its `Rtos/CyclicTasks/` skeleton creates the 1/5/10/50/100ms cyclic threads and only invokes the App entry points through the callback table (no upward static dependency).

![alt text](Documents/QSAR.png)

## Project File Structure

Project file structure is corresponding to the software architecture.

```
 S32K144_QSAR/ #Root 
 ├──App/ #Application (business logic + ASW scheduling entry points)
     └──inc/ #app_cycle.h: ASW cyclic entry points (RTOS_CyclicTasks table)
     └──src/ #app_cycle.c implementations + main.c (table assembly)
     └──Integration/ #J1939 integration: J1939_Stack glue (CanIf, CAN1)
         └──J1939/ #Open-SAE-J1939 open source stack (MIT), see Reference
     └──CMakeLists.txt 
 ├──Boot/ #Bootloader (bare-metal: no RTOS, no App; validates & jumps to App)
     └──inc/ 
     └──src/ 
     └──FlashDriver/ #FlashDriver for Boot to update App
     └──CMakeLists.txt 
 ├──Common/ #Common files
     └──*.c 
     └──*.h 
     └──CMakeLists.txt  
 ├──Mcal/ #Microcontroller Abstraction Layer
     └──Mcal_Cfg/ #EB Tresos raw configuration files (*.xdm) & auto-generated MCAL code output 
     └──Mcal_Modules/ #Original MCAL source, which is not provided in the remote repository 
     └──Stub_SchM.c #AUTOSAR SchM stub for MCAL compile
     └──CMakeLists.txt 
 ├──Middleware/Intermediate Layer between App and low‑level MCAL drivers
     └──api/ #Public application‑oriented header files
     └──Cal/ #Communication Abstraction Layer
     └──Csl/ #Communication Service Layer (CanTp, Uds, Flex_Can)
     └──Hal/ #Hardware Abstraction Layer (oled, w25qxx, Fls_Test)
     └──CMakeLists.txt 
 ├──Platform/ #Platform files provided from S32DS 
     └──devices/ 
     └──Linker_Files/ 
     └──nvic/ 
     └──Startup_Code/ 
     └──CMakeLists.txt 
 ├──Rtos/ #Real-Time Operation System (FreeRTOS adopted)
     └──CyclicTasks/ #periodic task skeleton: 1/5/10/50/100ms threads calling the ASW entries via callback table
     └──CMakeLists.txt
 ├──cmake/ #Compilation manner used by Cmake & Ninja
     └──build.bat
     └──clean&build.bat
     └──CMakeLists.txt #build both images in one pass (Bootloader & Application)
     └──gcc_arm_eabi_toolchain.cmake
     └──PreLoad.cmake
 ├──Documents/ #Memory_Map.md & reference for S32K144 
 ├──tests/ #x86 host test suite (Uds/CanTp/Fl logic with stubbed Can/Mcu, no MCAL needed)
     └──CMakeLists.txt 
 ├──tools/ #PC-side tooling: UDS flashing tester (tools/flash_app.py, python-can)
 ├──.github/ #GitHub Actions CI (x86 host tests)
 ├──legacy_makefile_build/ #Compilation manner used in the Makefile (Make a backup copy here, and no longer used in this project)
```

## Building Environment

Two compilation manners are provided in this project: the primary **CMake & Ninja** build system and a legacy  **Makefile build**  solution.

The  **CMake & Ninja**  workflow is the official, maintained compilation method for the master branch. Users only need to double-click `build.bat` or `clean&build.bat` inside the `cmake/` directory to complete the full build process automatically. All core project configuration files, including CMakeLists.txt, cross-compiler toolchain definition and preload scripts, are stored under the `cmake/` folder.
Each software module is compiled separately and packaged into static library `.a` files. Compiled artifacts are output to module‑specific `*_out` folders. All static libraries are further linked to generate final firmware outputs: `.elf`, `.hex`, `.s19` and `.map`.

One build pass produces **four images** (see `Documents/Memory_Map.md` for the partition authority):

| Image | Linked at | Content |
| ------------------ | -------- | ------------------------------------------ |
| `S32K144_QSAR_A.*` | `0x00010000` | Application, slot A (FreeRTOS, UDS/J1939 services; compiled once, linked twice) |
| `S32K144_QSAR_B.*` | `0x00046000` | Application, slot B (the identical object set, slot-tail metadata patched per slot) |
| `S32K144_Boot.*` | `0x00000000` | Bootloader (bare-metal: picks an A/B slot, validates, jumps; hosts the UDS flashing server) |
| `S32K144_FlashDriver.bin/.s19/.hex` | `0x1FFF8800` (SRAM_L) | Downloadable RAM flash driver (MCAL Fls behind the `FlsDrv_ApiType` table); the tester downloads it in every programming session and the Boot starts it via routine `31 FF02` |

Boot is bare-metal by design: it shares **Mcal** and parts of **Middleware** (Uds/CanTp/CanIf) with the App through static libraries, while its own MCAL slice (`Boot/src/boot_mcal.c`) keeps App-only peripherals out of the boot link. The Boot itself carries **no flash backend**: all erase/program work is done by the downloaded RAM flash driver, whose RAM-executed AC routines load to fixed SRAM_L slots (`0x1FFFD000/0x1FFFD100`) at each job start.

The  **Makefile build**  workflow in the `legacy_makefile_build/` directory only serves as a historical backup copy. It is based on the original Makefile build code (startup assembly, main.c, etc.) for cutting and adaptation, but is no longer used for routine compilation.

## Host Tests & CI

The Middleware communication services and the Boot flash-download state machine (Uds, CanTp, CanIf glue, `Boot/src/Fl.c`, `Common/Crc32.c`) are verified on **x86**: `tests/` compiles them with any host gcc and runs them against stubbed CAN/MCU boundaries - no hardware and no MCAL sources involved. GitHub Actions runs the suite automatically on every push and pull request (`.github/workflows/ci.yml`).

Local run:

```
cmake -S tests -B tests/build -G Ninja
cmake --build tests/build
./tests/build/host_tests
```

Firmware stays compiled locally with the S32DS arm-gcc toolchain (`cmake/build.bat`), which is the authoritative compiler; CI does not build the firmware images.

## Flashing (UDS reprogramming)

Artifacts coming out of `cmake/build.bat`:

| Artifact | Linked at | Role |
| ------------------------ | ------------ | ----------------------------------------------- |
| `S32K144_Boot.s19/.hex` | `0x00000000` | Resident bootloader (ROM); carries no flash backend - the flashing backend is downloaded at session start |
| `S32K144_QSAR_A.s19/.hex` | `0x00010000` | Application, slot A; the slot-tail `AppImageInfo` block (magic + version + imageEnd + whole-slot-image CRC + buildTime + metaCrc) is patched by `cmake/scripts/patch_crc.py --slot a` after the link |
| `S32K144_QSAR_B.s19/.hex` | `0x00046000` | Application, slot B (same object set, `--slot b` metadata) |
| `S32K144_FlashDriver.bin/.s19/.hex` | `0x1FFF8800` (SRAM_L) | Downloadable RAM flash driver; header crc32 + imageSize patched by `patch_crc.py` (mode `driver`). **The tester downloads the `.bin`** (contiguous, gap-free); the `.s19/.hex` are for debug tooling only and may carry address gaps |

Boot decision on every reset (read-only; the status sector `0x7F000` carries an append-only
activation journal, see `Common/AppSlots.h`): no flashing handover in the handshake block ->
pick a slot - the journal-active slot if its metadata is valid, otherwise the metadata-valid
slot with the larger `buildTime` (tie -> A) -> whole-image CRC over `[slotBase, slotInfo)`;
if that CRC fails the OTHER slot gets one retry (rollback to the previous version). Neither
slot boots -> park in the flashing session. Before the jump the Boot writes the activated
slot into the SRAM handshake (`BOOT_CMD_JUMP_TO_APP`), which the App shows as its `RUN:A/B`
OLED line. A broken download therefore always self-recovers into a programmable ECU.

Tester sequence (CAN0, physical 0x7E0 / 0x7E8, classic ISO-TP, 0x36 messages capped at
4095 bytes incl. SID + block counter = 4093 data bytes per block):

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

Notes:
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
- Security Access (27) is a two-stage unlock: the App (levels 01/02, 2-byte seed) gates the
  `10 02` handover, the Boot (levels 03/04, 4-byte seed) gates 31/34/36/37 - both answer
  NRC 0x33 while locked. The security state resets on every session change and across the
  App->Boot reset, so the Boot re-authenticates with its own levels. Wrong key -> 0x35, a key
  without a prior seed -> 0x24, the 3rd wrong key -> 0x36 plus a 10s delay (0x37 meanwhile),
  and every attempt requires a fresh seed; an already-unlocked ECU answers requestSeed with
  an all-zero seed. The seed/key algorithms are demo-grade (rotate-XOR constants, seeds mix an
  LCG with the tick counters) - swap `App/src/uds_sec.c` / `Boot/src/boot_security.c` for
  production; the generic state machine in `Uds.c` does not change.
- App DID services (22/2E) live in `App/src/uds_did.c` (the Boot answers 7F <sid> 11): the
  writable DIDs (F180 ECU version, F182 calibration data) are persisted to the external W25Q64
  (record at `0x00020000`, magic + CRC - see `Documents/Memory_Map.md`); 2E answers 7F 2E 78
  while the record commits and 6E after the read-back verify, so a written value survives the
  reset.

### PC-side flashing tool

The whole sequence above is automated by `tools/flash_app.py` (python-can based, PEAK PCAN by
default; other adapters via `--interface/--channel/--bitrate`), wrapped by two one-click batches:

| Batch | Intended scene |
| ------------------------------ | ------------------------------------------------------------- |
| `tools\flash_app_from_boot.bat` | board parked in / expected to fall into the Boot flashing session |
| `tools\flash_app_running.bat` | App is running, upgrade via the handover |

Both batches run the same `--mode auto` flow and are functionally identical: the tool probes
`10 03` first and routes by itself. A running App answers `50 03` (it requires the extended
session before handing over - default -> programming alone is NRC 0x24), is then unlocked
via `27 01`/`27 02` (handover gate) and sent `10 02`, which makes it reset silently while the
Boot announces `50 02`. The tool then unlocks the flashing services with `27 03`/`27 04` -
the handover reset cleared the security state, so the Boot always re-authenticates here (also
after the stale-session recovery re-entry). A parked Boot refuses `10 03` with NRC 0x12 and
answers a plain `10 02` directly. The App world / Boot world probe repeats for a few seconds,
so a handover started while the App is still booting is tolerated. A board answering 27 with
NRC 0x11 (pre-security build) is flashed without unlocking; 0x35/0x36/0x37 abort with the NRC
name (wait 10s or re-power).

Tool requirements (as validated on the reference setup):

| Component | Version |
| ----------------------------- | ------------------------------------------------------- |
| Python | 3.12 (anything 3.8+ should work) |
| python-can | 4.6.1 (`pip install python-can`, the only dependency) |
| PEAN PCAN driver setup | 5.1.5 (`PeakOemDrv.exe`): kernel driver `PCAN_USB` 5.1.5.20130 + user-mode `PCANBasic.dll` 5.x into System32 |
| Adapter | PEAK PCAN-USB (USB VID 0x0C72 PID 0x000C; PEAN-compatible clones work with the matching driver) |
| Bus | CAN0, 500 kbit/s classic, physical 0x7E0 / 0x7E8 |

Behavior beyond sending the frames:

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
- while the flashing session is up the board shows a 4-LED chase pattern (PTD16/15/1/0,
  250 ms per step) - the OLED is reserved for the normal jump path, where its seconds-long
  I2c draw would stall the bus-responsive flashing session;
- prints every step and maps negative responses to NRC names for easy correlation with `Fl.c`.

## Debugging Environment

- Debug Hardware: SEGGER J-Link Probe
- Debug Software: SEGGER Ozone GUI Debugger

## Reference and Copyright

- Reference for **CMake & Ninja** build system comes from author: https://gitee.com/qq353838430
- Reference for  **Makefile build**  solution comes from  _PlatformIntegration_TS_T40D2M10I1R0_  provided by  _S32K1XX_MCAL_4.3_RTM_1.0.1_  (no demo suppied after this version).
- The MCAL original source code under `Mcal/Mcal_Modules/` is supplied by NXP. It is not uploaded to the repository due to copyright restrictions.
- The J1939 protocol stack under `App/Integration/J1939/` is based on [Open-SAE-J1939](https://github.com/DanielMartensson/Open-SAE-J1939) by Daniel Mårtensson (MIT license, included in `App/Integration/J1939/LICENSE`); the platform glue (`INTERNAL_CALLBACK`) and persistence stubs were adapted for this project.
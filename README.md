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

## Software Architecture

This layered software architecture runs on the S32K144 microcontroller. All modules adopt a one-way downward dependency to decouple the software logic from the underlying hardware.

1. **Application** implements business logic, relying on **Middleware** and **RTOS**. **Middleware** encapsulates **Communication Service Layer**, **Communication Abstraction Layer** and **Hardware Abstraction Layer** with unified public APIs.

2. Within **Middleware**, **Communication Service Layer** invokes **Communication Abstraction Layer** for communication logic processing.

3. **Communication Abstraction Layer** and **Hardware Abstraction Layer** depend on low‑level **MCAL** drivers to access peripheral hardware.

4. **RTOS** obtains the system clock from the **MCAL** to implement task scheduling.

![alt text](Documents/QSAR.png)

## Project File Structure

Project file structure is corresponding to the software architecture.

```
 S32K144_QSAR/ #Root 
 ├──App/ #Application
     └──inc/ 
     └──src/ 
     └──CMakeLists.txt 
 ├──Boot/ #Bootloader (bare-metal: no RTOS, no App; validates & jumps to App)
     └──inc/ 
     └──src/ 
     └──CMakeLists.txt 
 ├──Common/ #Common header files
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
     └──Csl/ #Communication Service Layer (CanTp, Uds, J1939_Stack glue)
         └──J1939/ #Open-SAE-J1939 open source stack (MIT), see Reference
     └──Hal/ #Hardware Abstraction Layer (oled, w25qxx, Fls_Test)
     └──CMakeLists.txt 
 ├──Platform/ #Platform files provided from S32DS 
     └──devices/ 
     └──Linker_Files/ 
     └──nvic/ 
     └──Startup_Code/ 
     └──CMakeLists.txt 
 ├──Rtos/ #Real-Time Operation System (FreeRTOS adopted) 
     └──CMakeLists.txt  
 ├──cmake/ #Compilation manner used by Cmake & Ninja
     └──build.bat
     └──clean&build.bat
     └──CMakeLists.txt #build both images in one pass (Bootloader & Application)
     └──gcc_arm_eabi_toolchain.cmake
     └──PreLoad.cmake
 ├──Documents/ #Memory_Map.md & reference for S32K144 
 ├──tests/ #x86 host test suite (Uds/CanTp logic with stubbed Can/Mcu, no MCAL needed)
     └──CMakeLists.txt 
 ├──.github/ #GitHub Actions CI (x86 host tests)
 ├──legacy_makefile_build/ #Compilation manner used in the Makefile (Make a backup copy here, and no longer used in this project)
```

## Building Environment

Two compilation manners are provided in this project: the primary **CMake & Ninja** build system and a legacy  **Makefile build**  solution.

The  **CMake & Ninja**  workflow is the official, maintained compilation method for the master branch. Users only need to double-click `build.bat` or `clean&build.bat` inside the `cmake/` directory to complete the full build process automatically. All core project configuration files, including CMakeLists.txt, cross-compiler toolchain definition and preload scripts, are stored under the `cmake/` folder.
Each software module is compiled separately and packaged into static library `.a` files. Compiled artifacts are output to module‑specific `*_out` folders. All static libraries are further linked to generate final firmware outputs: `.elf`, `.hex`, `.s19` and `.map`.

One build pass produces **two images** (see `Documents/Memory_Map.md` for the partition authority):

| Image | Linked at | Content |
| ------------------ | -------- | ------------------------------------------ |
| `S32K144_QSAR.*` | `0x10000` | Application (FreeRTOS, UDS/J1939 services) |
| `S32K144_Boot.*` | `0x00000` | Bootloader (bare-metal: validates App, jumps; hosts the UDS flashing server) |

Boot is bare-metal by design: it shares **Mcal** and parts of **Middleware** (Uds/CanTp/CanIf) with the App through static libraries, while its own MCAL slice (`Boot/src/boot_mcal.c`) keeps App-only peripherals out of the boot link. A RAM-resident flash driver (`FlsDriver`, linked at `0x20000000`) is uploaded by the tester during flashing and does not occupy boot flash space.

The  **Makefile build**  workflow in the `legacy_makefile_build/` directory only serves as a historical backup copy. It is based on the original Makefile build code (startup assembly, main.c, etc.) for cutting and adaptation, but is no longer used for routine compilation.

## Host Tests & CI

The Middleware communication services (Uds, CanTp, CanIf glue) are verified on **x86**: `tests/` compiles them with any host gcc and runs them against stubbed CAN/MCU boundaries - no hardware and no MCAL sources involved. GitHub Actions runs the suite automatically on every push and pull request (`.github/workflows/ci.yml`).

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
- The J1939 protocol stack under `Middleware/Csl/J1939/` is based on [Open-SAE-J1939](https://github.com/DanielMartensson/Open-SAE-J1939) by Daniel Mårtensson (MIT license, included in `Middleware/Csl/J1939/LICENSE`); the platform glue (`INTERNAL_CALLBACK`) and persistence stubs were adapted for this project.
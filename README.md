# S32K144_QSAR

This project implements a cute software architecture (QSAR) for S32K144 automotive ECU, decoupled from the official S32DS IDE compilation workflow. Designed with reference to AUTOSAR standards, QSAR features easy maintenance, layered design and simple integration.

## Software Version List
| Component           | Version                                       |
|---------------------|-----------------------------------------------|
| EB tresos Studio    | 24.0.1                                        |
| AUTOSAR MCAL        | AUTOSAR 4.3.1 (S32K1XX_MCAL_4.3_RTM_1.0.5)    |
| Compiler Toolchain  | GCC ARM v6.3 (S32DS ARM v2.2)                 |
| Real-Time OS        | FreeRTOS 202604.00 LTS                        |
| CMake               | 4.3.4                                         |
| Ninja               | 1.13.2                                        |

## Project File Structure

``` 
 S32K144_QSAR/ #Root 
 ├──ASW/ 
 ├──BSW/ 
     └──Mcal/ 
         └──Mcal_Cfg/ #EB Tresos raw configuration files (*.xdm) & auto-generated MCAL code output 
         └──Mcal_Modules/ #Original MCAL source, which is not provided in the remote repository 
         └──CMakeLists.txt 
     └──Rtos/ #Real-Time Operation System (FreeRTOS adopted) 
 ├──build_by_makefile/ #Compilation manner used in the Makefile (Make a backup copy here, and no longer used in this project)
 ├──cmake/ #Compilation manner used by Cmake & Ninja
     └──build.bat
     └──CMakeLists.txt
     └──gcc_arm_eabi_toolchain.cmake
     └──PreLoad.cmake
 ├──Documents/ #Reference for S32K144 
 ├──Main/ 
     └──inc/ 
     └──src/ 
         └──main.c #Global entrance for system initialization 
 ├──Platform/ #Provided from S32DS 
     └──devices/ 
     └──Linker_Files/ 
     └──Startup_Code/ 
 ```

## Building Environment

Two compilation manners are provided in this project: the primary **CMake & Ninja** build system and a legacy  **Makefile build**  solution.

The  **CMake & Ninja**  workflow is the official, maintained compilation method for the master branch. Users only need to double-click `build.bat` inside the `cmake/` directory to complete the full build process automatically. All core project configuration files, including CMakeLists.txt, cross-compiler toolchain definition and preload scripts, are stored under the `cmake/` folder.

The  **Makefile build**  workflow in the `build_by_makefile/` directory only serves as a historical backup copy. It is based on the original Makefile build code (startup assembly, main.c, etc.) for cutting and adaptation, but is no longer used for routine compilation.

## Debugging Environment

- Debug Hardware: SEGGER J-Link Probe
- Debug Software: SEGGER Ozone GUI Debugger

## Reference and Copyright

- Reference for **CMake & Ninja** build system comes from author: https://gitee.com/qq353838430
- Reference for  **Makefile build**  solution comes from  _PlatformIntegration_TS_T40D2M10I1R0_  provided by  _S32K1XX_MCAL_4.3_RTM_1.0.1_  (no demo suppied after this version).
- The MCAL original source code under `BSW/Mcal/Mcal_Modules/` is not submitted to remote repository, which provided by NXP. And it is not avaliable in the remote repository for copyright.

# S32K144_QSAR

This project implements a cute software architecture (QSAR) for S32K144 automotive ECU, decoupled from the official S32DS IDE compilation workflow.

## Debugging Environment

The whole debugging workflow of this project is fully decoupled from the official NXP S32DS IDE.

- Debug Hardware: SEGGER J-Link Probe
- Debug Software: SEGGER Ozone GUI Debugger

## Build by makefile

- Usage: make.bat [OPTIONS]
- Targets: build / clean
- Example_build: make.bat build TOOLCHAIN=gcc
- Example_clean: make.bat clean

The makefile-based compilation is only used for the initial verification of the software operation. In the master branch, cmake is adopted for subsequent compilation.
This folder contains all the startup files and main.c, that compiled by the makefile. However, for the module of Mcal MCU, it relies on an external path.


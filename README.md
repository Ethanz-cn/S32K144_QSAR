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




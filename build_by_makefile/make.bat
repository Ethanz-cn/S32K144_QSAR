@echo off
:: tools paths
SET MAKE_DIR=C:\Users\78653\Desktop\embedded_software\tools\NXP\S32DS_ARM_v2.2\S32DS\build_tools\msys32\usr
SET GCC_DIR=C:\Users\78653\Desktop\embedded_software\tools\NXP\S32DS_ARM_v2.2\S32DS\build_tools\gcc_v6.3\gcc-6.3-arm32-eabi

:: help
IF "%1"=="-h" (
    echo Usage: make.bat [OPTIONS]
    echo Targets: build / clean
    echo Example_build: make.bat build TOOLCHAIN=gcc
    echo Example_clean: make.bat clean
    goto exit
)
IF "%1"=="help" (
    echo Usage: make.bat [OPTIONS]
    echo Targets: build / clean
    echo Example_build: make.bat build TOOLCHAIN=gcc
    echo Example_clean: make.bat clean
    goto exit
)
IF "%1"=="--help" (
    echo Usage: make.bat [OPTIONS]
    echo Targets: build / clean
    echo Example_build: make.bat build TOOLCHAIN=gcc
    echo Example_clean: make.bat clean
    goto exit
)

:: main logic
call %MAKE_DIR%\bin\make.exe -f makefile %*
:exit
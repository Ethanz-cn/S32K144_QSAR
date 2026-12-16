@echo off
chcp 65001 >nul
echo ======================================================================
echo  Flash the App - the App is running: 10 03 / 10 02 hands the session
echo  over to the Boot (App resets, Boot announces 50 02), then reprograms
echo ======================================================================
cd /d "%~dp0.."

rem ---- locate python: PATH first, then the py launcher, then the default
rem ---- per-user install (survives stale/partial PATH environments)
set "PYEXE="
where python >nul 2>&1 && set "PYEXE=python"
if not defined PYEXE where py >nul 2>&1 && set "PYEXE=py -3"
if not defined PYEXE if exist "%LocalAppData%\Programs\Python\Python312\python.exe" set "PYEXE=%LocalAppData%\Programs\Python\Python312\python.exe"
if not defined PYEXE (
    echo python not found - install Python 3.12 or fix your PATH
    pause
    exit /b 1
)
echo using: %PYEXE%

%PYEXE% tools\flash_app.py --mode auto --app-a cmake\build\S32K144_QSAR_A.hex --app-b cmake\build\S32K144_QSAR_B.hex --driver cmake\build\S32K144_FlashDriver.bin %*
echo.
pause

@echo off
chcp 65001 >nul
echo ======================================================================
echo  QSAR one-click compilation script, build the project after cleaning
echo ======================================================================

cd /d "%~dp0"

:: clean build folder before build
if exist build (
    rmdir /s /q build
    echo Old build cache and ninja build files have been cleared
)
mkdir build

cd build
echo.
echo Use Ninja as generator
cmake -C ../PreLoad.cmake -DCMAKE_MAKE_PROGRAM="C:/Users/78653/Desktop/embedded_software/tools/ninja-win/ninja.exe" ..

echo.
echo Start building: cmake --build .
cmake --build .

echo.
echo ======================================================================
echo Compilation complete, firmware output in the build directory
echo ======================================================================
pause
@echo off
chcp 65001 >nul
echo ======================================================================
echo  QSAR one-click compilation script, build the project without cleaning
echo ======================================================================

cd /d "%~dp0"

if not exist build mkdir build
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
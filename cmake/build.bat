@echo off
chcp 65001 >nul
echo ======================================
echo  QSAR 一键编译脚本
echo  执行流程：创建build目录 → cmake生成ninja构建文件 → 编译固件
echo ======================================

:: 切换到cmake脚本根目录
cd /d "%~dp0"

:: 创建build文件夹，不存在则新建
if not exist build (
    mkdir build
    echo 已创建build编译目录
)

cd build
echo.
echo 正在执行 cmake .. 生成Ninja构建规则
cmake ..

echo.
echo 开始编译工程 cmake --build .
cmake --build .

echo.
echo ======================================
echo 编译执行完成，elf/hex/s19/map 输出至build文件夹
echo ======================================
pause
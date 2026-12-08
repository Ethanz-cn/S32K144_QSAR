# -----------------------------------------------------------------------------
#  Cmake preload file, for generator setting
#  Project:       :  S32K144_QSAR Project
#  File Name      :  PreLoad.cmake
#  Last editor    :  Ethan_z                   2026/07/12                 V1.0
#  Adaptation     :  New Architecture with decoupled modules
#  Reference      :  https://gitee.com/qq353838430/freertos_s32k144evb_cmake
# -----------------------------------------------------------------------------

# use Ninja as generator MinGW Makefiles
# ninja: override with -DCMAKE_MAKE_PROGRAM=... ; falls back to PATH lookup
find_program(NINJA_EXE ninja)
if(NINJA_EXE)
    set(CMAKE_MAKE_PROGRAM "${NINJA_EXE}" CACHE INTERNAL "Path to ninja")
else()
    set(CMAKE_MAKE_PROGRAM "C:/Users/78653/Desktop/embedded_software/tools/ninja-win/ninja.exe" CACHE INTERNAL "Path to ninja")
endif()
set(CMAKE_GENERATOR "Ninja" CACHE INTERNAL "" FORCE)
# do not check asm compiler
set(CMAKE_ASM_COMPILER_ID_RUN TRUE CACHE INTERNAL "" FORCE)
# -----------------------------------------------------------------------------
#  Cmake Compiler File for Linaro gcc arm compiler
#  Project:       :  S32K144_QSAR Project
#  File Name      :  gcc_arm_eabi_toolchain.cmake
#  Last editor    :  Ethan_z                   2026/07/12                 V1.0
#  Adaptation     :  New Architecture with decoupled modules
#  Reference      :  https://gitee.com/qq353838430/freertos_s32k144evb_cmake
# -----------------------------------------------------------------------------

# user config -----------------------------------------------------------------
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ARM)

# ignoring #pragma GCC section [-Wunknown-pragmas]
add_compile_options(-Wno-unknown-pragmas)

set(TOOLCHAIN_PREFIX arm-none-eabi-)
# arm-none-eabi-gcc should be added to system path
# if(MINGW OR CYGWIN OR WIN32)
#     set(UTIL_SEARCH_CMD where)
# elseif(UNIX OR APPLE)
#     set(UTIL_SEARCH_CMD which)
# endif()
# Get toolchain folder
# execute_process(
#   COMMAND ${UTIL_SEARCH_CMD} ${TOOLCHAIN_PREFIX}gcc
#   OUTPUT_VARIABLE BINUTILS_PATH
#   OUTPUT_STRIP_TRAILING_WHITESPACE
# )
# get_filename_component(ARM_TOOLCHAIN_DIR ${BINUTILS_PATH} DIRECTORY)

# Toolchain location: override with -DARM_TOOLCHAIN_DIR=... on the cmake
# command line; the default below falls back to PATH lookup (find_program)
# and finally to the original author's S32DS installation.
set(ARM_TOOLCHAIN_DIR "ARM_TOOLCHAIN_DIR-NOTFOUND" CACHE PATH "arm-none-eabi toolchain bin directory")
if(NOT EXISTS "${ARM_TOOLCHAIN_DIR}")
    find_program(ARM_GCC_EXE arm-none-eabi-gcc)
    if(ARM_GCC_EXE)
        get_filename_component(ARM_TOOLCHAIN_DIR "${ARM_GCC_EXE}" DIRECTORY)
    else()
        set(ARM_TOOLCHAIN_DIR C:/Users/78653/Desktop/embedded_software/tools/NXP/S32DS_ARM_v2.2/S32DS/build_tools/gcc_v6.3/gcc-6.3-arm32-eabi/bin)
    endif()
    message(STATUS "ARM toolchain: ${ARM_TOOLCHAIN_DIR}")
endif()
get_filename_component(ARM_TOOLCHAIN_PARENT "${ARM_TOOLCHAIN_DIR}" DIRECTORY)
set(GCC_LIB_PATH "${ARM_TOOLCHAIN_PARENT}/arm-none-eabi/newlib" CACHE PATH "newlib sysroot")

# system config ,do not change or change it carefully--------------------------
# Without that flag CMake is not able to pass test compilation check
set(CMAKE_TRY_COMPILE_TARGET_TYPE   STATIC_LIBRARY)

# which compilers to use
set(CMAKE_AR                        ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}ar.exe)

set(CMAKE_ASM_COMPILER              ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}gcc.exe)
set(CMAKE_C_COMPILER                ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}gcc.exe)
set(CMAKE_CXX_COMPILER              ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}g++.exe)
set(CMAKE_OBJCOPY                   ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}objcopy.exe CACHE INTERNAL "objcopy tool")
set(CMAKE_GSIZE_UTIL                ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}size.exe CACHE INTERNAL "size tool")

set(CMAKE_GSREC_TOOL                ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}objcopy.exe)
set(CMAKE_GSIZE_TOOL                ${ARM_TOOLCHAIN_DIR}/${TOOLCHAIN_PREFIX}size.exe)

# set(CMAKE_C_FLAGS_DEBUG             "-g -O0" CACHE INTERNAL "")
# set(CMAKE_C_FLAGS_RELEASE           "-Os" CACHE INTERNAL "")
# set(CMAKE_CXX_FLAGS_DEBUG           "${CMAKE_C_FLAGS_DEBUG}" CACHE INTERNAL "")
# set(CMAKE_CXX_FLAGS_RELEASE         "${CMAKE_C_FLAGS_RELEASE}" CACHE INTERNAL "")

# setting compiler input parameter
# $<$<CONFIG:normal>:-Ospeed> generator expression only used in high version cmake
# https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html

set(C_OPTIONS "-n -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -fdata-sections -ffunction-sections --sysroot=${GCC_LIB_PATH} -Wall -O0 -gdwarf-4 -fdebug-prefix-map=${ROOT_DIR}=.")
set(ASM_OPTIONS ${C_OPTIONS})
set(CXX_OPTIONS ${C_OPTIONS})

set(LD_OPTIONS "-n -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -specs=nano.specs --sysroot=${GCC_LIB_PATH} -lc -lm -lnosys -Wl,-Map,${target_name}.map -Xlinker --gc-sections")

set(CMAKE_C_FLAGS ${C_OPTIONS})
set(CMAKE_CXX_FLAGS ${CXX_OPTIONS})
set(CMAKE_ASM_FLAGS ${ASM_OPTIONS})

# use cmakelist file: target_link_options to set ld options
set(CMAKE_EXE_LINKER_FLAGS ${LD_OPTIONS})
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES CMAKE_C_FLAGS CMAKE_CXX_FLAGS CMAKE_ASM_FLAGS)

# --------- Userdef linker -------
# set(CMAKE_C_LINK_EXECUTABLE "<CMAKE_C_COMPILER> <CMAKE_C_LINK_FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>")

set(CMAKE_FIND_ROOT_PATH ${BINUTILS_PATH})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
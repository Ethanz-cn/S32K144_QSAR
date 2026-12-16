# -----------------------------------------------------------------------------
#  Cmake File for cross paltform build
#  Project:       :  S32K144_QSAR Project
#  File Name      :  CMakeLists.txt
#  Last editor    :  Ethan_z                   2026/07/12                 V1.0
#  Adaptation     :  New Architecture with decoupled modules
#  Reference      :  https://gitee.com/qq353838430/freertos_s32k144evb_cmake
# -----------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# ===================== user config =====================
set(target_name "S32K144_QSAR")
# load the cross-compiler toolchain
include(${CMAKE_CURRENT_SOURCE_DIR}/gcc_arm_eabi_toolchain.cmake)
set(CMAKE_TOOLCHAIN_FILE "gcc_arm_eabi_toolchain.cmake")

# global variables in the project root directory (shared by all modules)
set(ROOT_DIR ${CMAKE_SOURCE_DIR}/../)
message(STATUS "Project Root Dir: ${ROOT_DIR}")
message(STATUS "Target name is set to ${target_name}")
message(STATUS "Generator is set to ${CMAKE_GENERATOR}")

# global preprocessor macros (applied uniformly across all modules)
add_definitions(
    -D CPU_S32K144HFT0VLLT
    -D USING_OS_FREERTOS
    -D S32K
    -D DEV_ERROR_DETECT
    -D AUTOSAR_OS_NOT_USED
)

# startup file, global path of link scripts
set(asm_startup_file "${ROOT_DIR}/Platform/Startup_Code/Startup_S32K144.S")
SET_SOURCE_FILES_PROPERTIES(${asm_startup_file} PROPERTIES LANGUAGE ASM)
# memory map (Documents/Memory_Map.md): boot 0x0-0xFFFF / slot A 0x10000-0x45FFF /
# slot B 0x46000-0x7BFFF / fls test 0x7C000-0x7EFFF / status sector 0x7F000-0x7FFFF
# the images are built in one pass; the App compiles ONCE and links twice
# (thin per-slot shells that INCLUDE the shared app_sections.ld)
set(app_link_script_dir "${ROOT_DIR}/Platform/Linker_Files")
set(app_link_script_A "${app_link_script_dir}/S32K1xx_app_flash_A.ld")
set(app_link_script_B "${app_link_script_dir}/S32K1xx_app_flash_B.ld")
set(boot_link_script "${ROOT_DIR}/Platform/Linker_Files/S32K1xx_boot_flash.ld")
set(flash_driver_link_script "${ROOT_DIR}/Platform/Linker_Files/S32K1xx_flash_driver.ld")

# global third-party library directory
set(lib_folder "")

# ===================== standard configuration =====================
project(${target_name}_prj LANGUAGES C CXX ASM)
# C++11
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# C99
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# ===================== recursive traversal of general macros =====================
MACRO(SUBDIRLIST result curdir)
  SET(dirlist "")
  LIST(APPEND dirlist ${curdir})
  FILE(GLOB_RECURSE children LIST_DIRECTORIES true ${curdir}/*)
  FOREACH(child ${children})
    IF(IS_DIRECTORY ${child})
      FILE(GLOB tp_files ${child}/*.*)
      IF(tp_files)
        LIST(APPEND dirlist ${child})
      ENDIF()
    ENDIF()
  ENDFOREACH()
  SET(${result} ${dirlist})
ENDMACRO()

# ===================== introduce new architecture modules =====================
# strictly from the bottom up
add_subdirectory(${ROOT_DIR}/Common Common_out)
add_subdirectory(${ROOT_DIR}/Platform Platform_out)

# Python: post-build CRC patcher for the App image metadata and the RAM
# flash driver header (see cmake/scripts/patch_crc.py, modes "app"/"driver")
find_package(Python3 COMPONENTS Interpreter REQUIRED)
add_subdirectory(${ROOT_DIR}/Mcal Mcal_out)
add_subdirectory(${ROOT_DIR}/Rtos Rtos_out)
add_subdirectory(${ROOT_DIR}/Middleware Middleware_out)
add_subdirectory(${ROOT_DIR}/App App_out)
add_subdirectory(${ROOT_DIR}/Boot Boot_out)

include_directories(
    ${COMMON_HEADER_DIRS}
)
# ===================== dependency is established layer by layer from the top to bottom =====================
set(all_module_libs
    App_lib

    Common_lib

    -Wl,--whole-archive
    Middleware_lib
    -Wl,--no-whole-archive
    
    Rtos_lib

    -Wl,--whole-archive
    Mcal_lib
    -Wl,--no-whole-archive

    Platform_lib
)
# =====================  generate the A/B slot elf targets =====================
# App compiled once (App_lib and all shared module libs), linked twice: the
# only difference between the two images is the linker script (MEMORY +
# APP_IMAGE_INFO_ADDR of the slot, Common/AppSlots.h). image_info.o carries
# sentinel metadata (Common/AppImageInfo.h); patch_crc.py --slot a|b rewrites
# imageEnd/crc32/buildTime/metaCrc per slot after the link. One POST_BUILD
# per target, patching .s19 and .hex so the Boot reads consistent values no
# matter which artifact the tester downloads.
foreach(app_slot A B)
    string(TOLOWER ${app_slot} app_slot_lc)
    set(EXECUTABLE ${target_name}_${app_slot}.elf)
    add_executable(${EXECUTABLE} ${asm_startup_file})
    # own map file: the toolchain LD_OPTIONS hardcodes -Map S32K144_QSAR.map
    target_link_options(${EXECUTABLE} PRIVATE
        -T ${app_link_script_${app_slot}}
        -L ${app_link_script_dir}
        -Wl,-Map,${target_name}_${app_slot}.map)
    # force image_info.o: the metadata block is never referenced by code, a
    # plain archive scan would drop it and the patched fields would never
    # reach the image (same pattern as the Boot's -u Fls_Flash_AccessCode)
    target_link_options(${EXECUTABLE} PRIVATE -Wl,-u,gAppImageInfo)
    # link all the static libraries of the sub-modules
    target_link_libraries(${EXECUTABLE} ${all_module_libs})

    # ===================== get lib files =====================
    if (lib_folder)
      foreach(lib_dir ${lib_folder})
        link_directories(${lib_dir})
        file(GLOB lib_a_files "${lib_dir}/*.a")
        file(GLOB lib_o_files "${lib_dir}/*.o")
        file(GLOB lib_obj_files "${lib_dir}/*.obj")
        file(GLOB lib_so_files "${lib_dir}/*.so")
        file(GLOB lib_lib_files "${lib_dir}/*.lib")
        list(APPEND lib_files ${lib_a_files} ${lib_obj_files} ${lib_o_files} ${lib_so_files} ${lib_lib_files})
      endforeach()
      target_link_libraries(${EXECUTABLE} ${lib_files})
    endif()

    add_custom_command(TARGET ${EXECUTABLE}
            POST_BUILD
            COMMAND ${CMAKE_GSIZE_TOOL} ${EXECUTABLE}
            COMMAND ${CMAKE_GSREC_TOOL} -O srec ${EXECUTABLE} ${target_name}_${app_slot}.s19
            COMMAND ${CMAKE_GSREC_TOOL} -O ihex ${EXECUTABLE} ${target_name}_${app_slot}.hex
            # slot metadata (imageEnd + whole-slot-image CRC + buildTime +
            # metaCrc) into the .s19/.hex (Common/AppImageInfo.h v2)
            COMMAND ${Python3_EXECUTABLE} ${ROOT_DIR}/cmake/scripts/patch_crc.py app --slot ${app_slot_lc}
                    ${CMAKE_BINARY_DIR}/${target_name}_${app_slot}.s19 ${CMAKE_BINARY_DIR}/${target_name}_${app_slot}.hex
            COMMAND echo [Work done! Generated ${target_name}_${app_slot}.hex ${target_name}_${app_slot}.s19])
endforeach()
# =====================  generate the boot elf target =====================
# bare-metal image: no Rtos, no App. Boot owns its MCAL slice (Boot/src/
# boot_mcal.c) so the shared Hal objects never enter this link. The Can
# driver and CanIf callbacks reference each other across archives, so the
# two libraries are grouped for rescan; --gc-sections keeps only what the
# UDS flashing path needs (Can + CanIf + CanTp), the rest (J1939, Hal
# drivers) is dropped.
set(BOOT_EXECUTABLE S32K144_Boot.elf)
add_executable(${BOOT_EXECUTABLE} ${asm_startup_file})
# own map file: the toolchain LD_OPTIONS hardcodes -Map S32K144_QSAR.map
target_link_options(${BOOT_EXECUTABLE} PRIVATE -T ${boot_link_script} -Wl,-Map,S32K144_Boot.map)
target_link_libraries(${BOOT_EXECUTABLE}
    Boot_lib
    Common_lib
    -Wl,--start-group
    Mcal_lib
    Middleware_lib
    -Wl,--end-group
    Platform_lib
)

add_custom_command(TARGET ${BOOT_EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSIZE_TOOL} ${BOOT_EXECUTABLE}
        COMMAND echo [Work done! Generated ${BOOT_EXECUTABLE}])

add_custom_command(TARGET ${BOOT_EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSREC_TOOL} -O srec ${BOOT_EXECUTABLE} S32K144_Boot.s19
        COMMAND ${CMAKE_GSREC_TOOL} -O ihex ${BOOT_EXECUTABLE} S32K144_Boot.hex
        COMMAND echo [Work done! Generated S32K144_Boot.hex S32K144_Boot.s19])

# =====================  generate the RAM flash driver elf target =====================
# RAM image linked at FLASH_DRIVER_BASE (0x1FFF8800, see Common/FlashDriverInfo.h),
# sources under Boot/FlashDriver: one translation unit + the MCAL Fls objects
# pulled from Mcal_lib by --gc-sections (Fls.c/Fls_Flash.c/Fls_IPW.c/Fls_Ac.c +
# generated config). The tester downloads the .bin via 0x34/0x36/0x37, the Boot
# validates the header (magic + CRC, patched post-build below) and starts it
# with routine 0xFF02. -nostartfiles: no crt0/startup - nothing resets into this
# image, the Boot calls its API table directly; the driver clears its own .bss
# on first init. NOT part of Boot_lib: Boot's glob only covers Boot/src.
set(FLDRV_EXECUTABLE S32K144_FlashDriver.elf)
add_executable(${FLDRV_EXECUTABLE} ${ROOT_DIR}/Boot/FlashDriver/src/fls_driver.c)
target_include_directories(${FLDRV_EXECUTABLE} PRIVATE
    ${ROOT_DIR}/Boot/FlashDriver/inc
    ${MCAL_HEADER_DIRS}
    ${PLATFORM_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)
# own map file: the toolchain LD_OPTIONS hardcodes -Map S32K144_QSAR.map
target_link_options(${FLDRV_EXECUTABLE} PRIVATE -T ${flash_driver_link_script} -Wl,-Map,S32K144_FlashDriver.map)
target_link_options(${FLDRV_EXECUTABLE} PRIVATE -nostartfiles)
target_link_libraries(${FLDRV_EXECUTABLE}
    Mcal_lib
    # Force-load Fls_Ac.o: Fls_Flash_AccessCode is never referenced directly
    # (Fls calls it through the RAM copy at FlsAcErase/FlsAcWrite), so a plain
    # archive scan would drop Fls_Ac.o and the .acfls_code_rom section
    # (Fls_ACEraseSize) would stay empty - the erase/program AC call would
    # then jump into uninitialized SRAM.
    -Wl,-u,Fls_Flash_AccessCode
)

add_custom_command(TARGET ${FLDRV_EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSIZE_TOOL} ${FLDRV_EXECUTABLE}
        # .bin is the download artifact (contiguous, gap-free); .s19/.hex are
        # patched as well for debug tooling but may carry address gaps
        COMMAND ${CMAKE_GSREC_TOOL} -O binary ${FLDRV_EXECUTABLE} S32K144_FlashDriver.bin
        COMMAND ${CMAKE_GSREC_TOOL} -O srec ${FLDRV_EXECUTABLE} S32K144_FlashDriver.s19
        COMMAND ${CMAKE_GSREC_TOOL} -O ihex ${FLDRV_EXECUTABLE} S32K144_FlashDriver.hex
        # header crc32 + imageSize into bin/.s19/.hex (Common/FlashDriverInfo.h)
        COMMAND ${Python3_EXECUTABLE} ${ROOT_DIR}/cmake/scripts/patch_crc.py driver
                ${CMAKE_BINARY_DIR}/S32K144_FlashDriver.bin
                ${CMAKE_BINARY_DIR}/S32K144_FlashDriver.s19
                ${CMAKE_BINARY_DIR}/S32K144_FlashDriver.hex
        COMMAND echo [Work done! Generated S32K144_FlashDriver.bin .hex .s19])

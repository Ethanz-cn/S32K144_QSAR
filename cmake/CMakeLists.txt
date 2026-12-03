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

# startup file, global path of link script
set(asm_startup_file "${ROOT_DIR}/Platform/Startup_Code/Startup_S32K144.S")
SET_SOURCE_FILES_PROPERTIES(${asm_startup_file} PROPERTIES LANGUAGE ASM)
# memory map (Documents/Memory_Map.md): boot 0x0-0xFFFF / app 0x10000-0x7BFFF / fls test 0x7C000-0x7FFFF
# -DBOOT_BUILD=ON links the bootloader image once the boot project exists
if(BOOT_BUILD)
    set(link_script_file "${ROOT_DIR}/Platform/Linker_Files/S32K1xx_boot_flash.ld")
else()
    set(link_script_file "${ROOT_DIR}/Platform/Linker_Files/S32K1xx_app_flash.ld")
endif()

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
add_subdirectory(${ROOT_DIR}/Mcal Mcal_out)
add_subdirectory(${ROOT_DIR}/Rtos Rtos_out)
add_subdirectory(${ROOT_DIR}/Middleware Middleware_out)
add_subdirectory(${ROOT_DIR}/App App_out)

include_directories(
    ${COMMON_HEADER_DIRS}
)
# ===================== dependency is established layer by layer from the top to bottom =====================
set(all_module_libs
    App_lib

    -Wl,--whole-archive
    Middleware_lib
    -Wl,--no-whole-archive
    
    Rtos_lib

    -Wl,--whole-archive
    Mcal_lib
    -Wl,--no-whole-archive

    Platform_lib
)
# =====================  generate the final elf target =====================
set(EXECUTABLE ${target_name}.elf)
add_executable(${EXECUTABLE} ${asm_startup_file})
# link script configuration
target_link_options(${EXECUTABLE} PRIVATE -T ${link_script_file})
# link all the static libraries of the sub-modules
target_link_libraries(${EXECUTABLE} ${all_module_libs})

# ===================== get lib files =====================
if (lib_folder)
  message("\n#### Extern Lib Files ####")
  foreach(lib_dir ${lib_folder})
    link_directories(${lib_dir})
    file(GLOB lib_a_files "${lib_dir}/*.a")
    file(GLOB lib_o_files "${lib_dir}/*.o")
    file(GLOB lib_obj_files "${lib_dir}/*.obj")
    file(GLOB lib_so_files "${lib_dir}/*.so")
    file(GLOB lib_lib_files "${lib_dir}/*.lib")
    list(APPEND lib_files ${lib_a_files} ${lib_obj_files} ${lib_o_files} ${lib_so_files} ${lib_lib_files})
  endforeach()
  list(LENGTH lib_files lib_files_no)
  message(STATUS "lib files no. = ${lib_files_no}")
  target_link_libraries(${EXECUTABLE} ${lib_files})
endif()

# ===================== post build =====================
add_custom_command(TARGET ${EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSIZE_TOOL} ${EXECUTABLE}
        COMMAND echo [Work done! Generated ${target_name}.elf])

add_custom_command(TARGET ${EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSREC_TOOL} -O srec ${EXECUTABLE} ${target_name}.s19
        COMMAND ${CMAKE_GSREC_TOOL} -O ihex ${EXECUTABLE} ${target_name}.hex
        COMMAND echo [Work done! Generated ${target_name}.hex ${target_name}.s19])

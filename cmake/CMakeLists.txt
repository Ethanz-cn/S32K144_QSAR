# -----------------------------------------------------------------------------
#  Cmake File for cross paltform build - TOP LEVEL
#  File Name      :  cmake/CMakeLists.txt
#  CMake Version  :  V3.17.2
#  Author         :  shibo jiang
#  Adapted        :  New Architecture: App / HAL / Mcal / Platform
# -----------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# ===================== 1. 全局用户配置 =====================
option(CMAKE_DEBUG "Whether use debug type" ON)
set(target_name "S32K144_QSAR")
# 加载交叉编译器工具链
include(${CMAKE_CURRENT_SOURCE_DIR}/gcc_arm_eabi_toolchain.cmake)
set(CMAKE_TOOLCHAIN_FILE "gcc_arm_eabi_toolchain.cmake")

# 工程根目录全局变量（所有子模块共用）
set(ROOT_DIR ${CMAKE_SOURCE_DIR}/../)
message(STATUS "Project Root Dir: ${ROOT_DIR}")
message(STATUS "Target name is set to ${target_name}")
message(STATUS "Generator is set to ${CMAKE_GENERATOR}")

# 全局预编译宏（所有模块统一生效）
add_definitions(
    -D CPU_S32K144HFT0VLLT
    -D USING_OS_FREERTOS
    -D S32K
    -D DEV_ERROR_DETECT
    -D AUTOSAR_OS_NOT_USED
)

# 汇编启动文件、链接脚本全局路径
set(asm_startup_file "${ROOT_DIR}/Platform/Startup_Code/Startup_S32K144.S")
SET_SOURCE_FILES_PROPERTIES(${asm_startup_file} PROPERTIES LANGUAGE ASM)
set(link_script_file "${ROOT_DIR}/Platform/Linker_Files/S32K1xx_flash.ld")

# 第三方库目录（全局）
set(lib_folder "")

# ===================== 2. 工程语言标准配置 =====================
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

# ===================== 3. 递归遍历通用宏（全局定义，子模块复用） =====================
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

# ===================== 4. 分层引入新架构模块（严格自底向上） =====================
# 顶层CMake 添加这一行，放在所有add_subdirectory最前面
add_subdirectory(${ROOT_DIR}/Common Common_out)
# 底层基础
add_subdirectory(${ROOT_DIR}/Platform Platform_out)
add_subdirectory(${ROOT_DIR}/Mcal Mcal_out)
add_subdirectory(${ROOT_DIR}/RTOS RTOS_out)
# 中层硬件抽象
add_subdirectory(${ROOT_DIR}/HAL HAL_out)
# 顶层应用
add_subdirectory(${ROOT_DIR}/App App_out)

include_directories(
    ${COMMON_HEADER_DIRS}
)
# ===================== 5. # 从最上层应用 → 逐层往下依赖，被依赖库写在前，使用者在后 =====================
set(all_module_libs
    App_lib
    HAL_lib
    -Wl,--whole-archive
    RTOS_lib
    -Wl,--whole-archive
    Mcal_lib
    -Wl,--no-whole-archive
    Platform_lib
)
# ===================== 6. 生成最终可执行elf目标 =====================
set(EXECUTABLE ${target_name}.elf)
add_executable(${EXECUTABLE} ${asm_startup_file})
# 链接脚本配置
target_link_options(${EXECUTABLE} PRIVATE -T ${link_script_file})
# 链接所有子模块静态库
target_link_libraries(${EXECUTABLE} ${all_module_libs})

# ===================== 7. 外部库链接（保持原有逻辑） =====================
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

# ===================== 8. Post-build 后处理：size、hex、s19 =====================
add_custom_command(TARGET ${EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSIZE_TOOL} ${EXECUTABLE}
        COMMAND echo [Work done! Generated ${target_name}.elf])

add_custom_command(TARGET ${EXECUTABLE}
        POST_BUILD
        COMMAND ${CMAKE_GSREC_TOOL} -O srec ${EXECUTABLE} ${target_name}.s19
        COMMAND ${CMAKE_GSREC_TOOL} -O ihex ${EXECUTABLE} ${target_name}.hex
        COMMAND echo [Work done! Generated ${target_name}.hex ${target_name}.s19])

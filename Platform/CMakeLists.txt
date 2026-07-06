# Platform子模块：设备头文件、启动代码、链接脚本
# 依赖顶层全局宏：ROOT_DIR、SUBDIRLIST

# 1. 递归收集Platform下所有子目录（用于头文件+源码）
SUBDIRLIST(PLATFORM_SUBDIRS ${CMAKE_CURRENT_SOURCE_DIR})
list(REMOVE_DUPLICATES PLATFORM_SUBDIRS)

# 2. 全局添加所有头文件路径
foreach(sub_dir ${PLATFORM_SUBDIRS})
    include_directories(${sub_dir})
endforeach()

# 3. 收集所有C源码
set(platform_src "")
foreach(sub_dir ${PLATFORM_SUBDIRS})
    aux_source_directory(${sub_dir} temp_src)
    list(APPEND platform_src ${temp_src})
endforeach()

# 4. 生成静态库，库名固定 Platform_lib
add_library(Platform_lib STATIC ${platform_src})
# MCAL子模块：自动生成代码+原厂MCAL驱动源码
# 依赖顶层全局宏：ROOT_DIR、SUBDIRLIST

# 递归收集Mcal下全部子目录
SUBDIRLIST(MCAL_SUBDIRS ${CMAKE_CURRENT_SOURCE_DIR})
list(REMOVE_DUPLICATES MCAL_SUBDIRS)

# 添加全部头文件路径
foreach(sub_dir ${MCAL_SUBDIRS})
    include_directories(${sub_dir})
endforeach()

# 收集所有C源码
set(mcal_src "")
foreach(sub_dir ${MCAL_SUBDIRS})
    aux_source_directory(${sub_dir} temp_src)
    list(APPEND mcal_src ${temp_src})
endforeach()

# 生成MCAL静态库
add_library(Mcal_lib STATIC ${mcal_src})
# ASW 应用业务层子模块
# 依赖顶层全局宏：ROOT_DIR、SUBDIRLIST

SUBDIRLIST(ASW_SUBDIRS ${CMAKE_CURRENT_SOURCE_DIR})
list(REMOVE_DUPLICATES ASW_SUBDIRS)

foreach(sub_dir ${ASW_SUBDIRS})
    include_directories(${sub_dir})
endforeach()

set(asw_src "")
foreach(sub_dir ${ASW_SUBDIRS})
    aux_source_directory(${sub_dir} temp_src)
    list(APPEND asw_src ${temp_src})
endforeach()

add_library(ASW_lib STATIC ${asw_src})
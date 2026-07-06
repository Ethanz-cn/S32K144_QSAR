# Main/CMakeLists.txt
SUBDIRLIST(MAIN_SUBDIRS ${CMAKE_CURRENT_SOURCE_DIR})
list(REMOVE_DUPLICATES MAIN_SUBDIRS)

# 1. 先添加自身头文件路径
foreach(sub_dir ${MAIN_SUBDIRS})
    include_directories(${sub_dir})
endforeach()

# 2. 收集当前模块源码
set(main_src "")
foreach(sub_dir ${MAIN_SUBDIRS})
    aux_source_directory(${sub_dir} temp_src)
    list(APPEND main_src ${temp_src})
endforeach()

# ========== 关键：先创建静态库目标 ==========
add_library(Main_lib STATIC ${main_src})

# ========== 再添加BSW头文件、绑定依赖（放到add_library之后） ==========
# 引入BSW所有MCAL头文件路径
include_directories(${BSW_HEADER_DIRS})
# 链接BSW底层库
target_link_libraries(Main_lib PRIVATE ${BSW_ALL_LIBS})
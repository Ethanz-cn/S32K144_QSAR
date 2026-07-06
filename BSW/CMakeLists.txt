# BSW总入口
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/Mcal Mcal_out)
# 暂时注释Rtos，不集成RTOS
# add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/Rtos Rtos_out)

# 传递BSW子库给顶层
set(BSW_ALL_LIBS
    Mcal_lib
    PARENT_SCOPE
)

# 递归收集BSW下全部带文件的目录（包含Mcal_Cfg、Mcal_Modules所有inc路径）
SUBDIRLIST(BSW_HEADER_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
list(REMOVE_DUPLICATES BSW_HEADER_DIRS)
# 把BSW所有头文件目录向上传递到顶层cmake
set(BSW_HEADER_DIRS ${BSW_HEADER_DIRS} PARENT_SCOPE)
cmake_minimum_required(VERSION 3.10)

# 递归抓取Common全部子目录
SUBDIRLIST(COMMON_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
# 向上把Common头文件路径暴露给所有子模块
set(COMMON_HEADER_DIRS ${COMMON_DIRS} PARENT_SCOPE)

# Common只放头文件没有.c，不用add_library
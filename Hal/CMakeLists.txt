cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE HAL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
)

SUBDIRLIST(HAL_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(HAL_HEADER_DIRS ${HAL_DIRS} PARENT_SCOPE)

add_library(HAL_lib STATIC ${HAL_SRCS})
target_include_directories(HAL_lib PRIVATE
    ${HAL_DIRS}
    ${MCAL_HEADER_DIRS}
    ${PLATFORM_HEADER_DIRS}
    # 新增Common头文件检索路径
    ${COMMON_HEADER_DIRS}
)
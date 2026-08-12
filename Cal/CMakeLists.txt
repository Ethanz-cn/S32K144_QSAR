cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE Cal_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
)

SUBDIRLIST(Cal_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(CAL_HEADER_DIRS ${Cal_DIRS} PARENT_SCOPE)

add_library(Cal_lib STATIC ${Cal_SRCS})
target_include_directories(Cal_lib PRIVATE
    ${Cal_DIRS}
    ${MCAL_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)
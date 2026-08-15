cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE CAL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
)

SUBDIRLIST(CAL_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(CAL_HEADER_DIRS ${CAL_DIRS} PARENT_SCOPE)

add_library(Cal_lib STATIC ${CAL_SRCS})
target_include_directories(Cal_lib PRIVATE
    ${CAL_DIRS}
    ${MCAL_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)
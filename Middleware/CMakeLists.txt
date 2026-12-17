cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE MIDDLEWARE_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Hal/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Cal/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Csl/src/*.c
)
# the J1939 stack + glue live in the App module now (App/Integration)

SUBDIRLIST(MIDDLEWARE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(MIDDLEWARE_HEADER_DIRS ${MIDDLEWARE_DIRS} PARENT_SCOPE)

add_library(Middleware_lib STATIC ${MIDDLEWARE_SRCS})
target_include_directories(Middleware_lib PRIVATE
    ${MIDDLEWARE_DIRS}
    ${MCAL_HEADER_DIRS}
    ${PLATFORM_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)
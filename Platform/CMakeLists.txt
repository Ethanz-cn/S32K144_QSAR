cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE PLATFORM_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/devices/S32K144/startup/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Startup_Code/*.c
)

SUBDIRLIST(PLATFORM_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(PLATFORM_HEADER_DIRS ${PLATFORM_DIRS} PARENT_SCOPE)

add_library(Platform_lib STATIC ${PLATFORM_SRCS})
target_include_directories(Platform_lib PRIVATE ${PLATFORM_DIRS})

# 删掉：target_link_libraries(Platform_lib PRIVATE ...)
cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE APP_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
)

SUBDIRLIST(APP_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(APP_HEADER_DIRS ${APP_DIRS} PARENT_SCOPE)

add_library(App_lib STATIC ${APP_SRCS})
target_include_directories(App_lib PRIVATE
    ${APP_DIRS}
    ${HAL_HEADER_DIRS}
    ${MCAL_HEADER_DIRS}
    ${PLATFORM_HEADER_DIRS}
    # 新增Common头文件检索路径
    ${COMMON_HEADER_DIRS}
)

# 删掉：target_link_libraries(App_lib PRIVATE HAL_lib)
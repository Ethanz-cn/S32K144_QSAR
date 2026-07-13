cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE MCAL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Cfg/output/generated/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/*/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Stub_SchM.c 
)

SUBDIRLIST(MCAL_ALL_INC_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(MCAL_HEADER_DIRS ${MCAL_ALL_INC_DIRS} PARENT_SCOPE)

add_library(Mcal_lib STATIC ${MCAL_SRCS})
target_include_directories(Mcal_lib PRIVATE
    ${MCAL_ALL_INC_DIRS}
    ${PLATFORM_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)

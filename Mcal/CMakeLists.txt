cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE MCAL_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Cfg/output/generated/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Stub_SchM.c 
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Base/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Mcu/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Port/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Dio/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/I2c/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Adc/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Mcl/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Pwm/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Icu/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Gpt/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Det/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Spi/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Can/src/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Mcal_Modules/Fls/src/*.c
)

SUBDIRLIST(MCAL_ALL_INC_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(MCAL_HEADER_DIRS ${MCAL_ALL_INC_DIRS} PARENT_SCOPE)

add_library(Mcal_lib STATIC ${MCAL_SRCS})
target_include_directories(Mcal_lib PRIVATE
    ${MCAL_ALL_INC_DIRS}
    ${PLATFORM_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)

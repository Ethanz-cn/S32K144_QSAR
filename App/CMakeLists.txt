cmake_minimum_required(VERSION 3.10)

file(GLOB_RECURSE APP_SRCS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.c
    # Integration sublayer: the J1939 stack glue + the Open-SAE-J1939 stack
    ${CMAKE_CURRENT_SOURCE_DIR}/Integration/J1939_Stack.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Integration/J1939/*.c
)

SUBDIRLIST(APP_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(APP_HEADER_DIRS ${APP_DIRS} PARENT_SCOPE)

# Open-SAE-J1939 uses the INTERNAL_CALLBACK platform, see
# Integration/J1939/Hardware/Hardware.h (define moved here from Middleware
# together with the stack)
add_definitions(-DOPENSAE_J1939_TARGET_PLATFORM=6)

add_library(App_lib STATIC ${APP_SRCS})
# MCAL headers needed transitively: Integration/J1939_Stack.c includes the
# Cal Manual_CanIf.h, which exposes the Mcal Can/Mcu types
target_include_directories(App_lib PRIVATE
    ${APP_DIRS}
    ${MIDDLEWARE_HEADER_DIRS}
    ${MCAL_HEADER_DIRS}
    ${RTOS_HEADER_DIRS}
    ${COMMON_HEADER_DIRS}
)
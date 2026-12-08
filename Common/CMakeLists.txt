cmake_minimum_required(VERSION 3.10)

SUBDIRLIST(COMMON_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
set(COMMON_HEADER_DIRS ${COMMON_DIRS} PARENT_SCOPE)

# cross-image code shared by the App and the Boot links (CRC-32 for the
# flashing stack: Boot_IsAppValid / Fl chunked verification)
file(GLOB_RECURSE COMMON_SRCS ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
add_library(Common_lib STATIC ${COMMON_SRCS})
target_include_directories(Common_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

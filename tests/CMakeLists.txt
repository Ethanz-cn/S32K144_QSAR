# -----------------------------------------------------------------------------
#  Cmake File for the x86 host test suite
#  Project:       :  S32K144_QSAR
#  Description    :  Builds the pure-logic Middleware modules (Uds, CanTp,
#                    Manual_CanIf) with the HOST compiler and runs them
#                    against stub Can/Mcu boundaries. No MCAL sources are
#                    needed, so this also runs on any CI machine.
#  Usage          :  cmake -S tests -B tests/build -G Ninja
#                    cmake --build tests/build
#                    ./tests/build/host_tests
# -----------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.10)
project(s32k144_host_tests C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS OFF)
# debug info: the suite must be debuggable when a case crashes the process
add_compile_options(-g)

set(ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(host_tests
    # modules under test (the same objects that go into the firmware)
    ${ROOT_DIR}/Middleware/Csl/src/Uds.c
    ${ROOT_DIR}/Middleware/Csl/src/CanTp.c
    ${ROOT_DIR}/Boot/src/Fl.c
    ${ROOT_DIR}/Middleware/Cal/src/Manual_CanIf.c
    ${ROOT_DIR}/Common/Crc32.c
    ${ROOT_DIR}/Common/AppSlots.c
    # stub boundary (Can.h / Mcu.h / CanIf_*.h / oled.h) + test backing store
    stubs/Can_stub.c
    stubs/Mcu_stub.c
    stubs/Oled_stub.c
    stubs/test_globals.c
    # suites
    test_uds.c
    test_cantp.c
    test_fl.c
    test_slots.c
    test_main.c
)

# stub headers FIRST: they shadow the MCAL Can.h/Mcu.h/CanIf_*.h that the
# repository does not ship (copyright, see Mcal/Mcal_Modules/readme.txt)
target_include_directories(host_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${CMAKE_CURRENT_SOURCE_DIR}/framework
    ${ROOT_DIR}/Common
    ${ROOT_DIR}/Middleware/Csl/inc
    ${ROOT_DIR}/Middleware/Cal/inc
    ${ROOT_DIR}/Boot/inc
)

# force-include test_globals.h into every TU: it declares the handshake
# backing store AND defines BOOT_HANDSHAKE_ADDR before Common/
# Boot_Handshake.h expands (whose #ifndef guard keeps its own address) -
# Uds.c writes through the BOOT_HANDSHAKE macro inside its own TU
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(host_tests PRIVATE
        -include ${CMAKE_CURRENT_SOURCE_DIR}/stubs/test_globals.h
    )
endif()

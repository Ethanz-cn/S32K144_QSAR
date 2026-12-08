/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_globals.h
 * Description: Force-included into every test translation unit (gcc
 *              -include, see tests/CMakeLists.txt). Declares the process
 *              memory backing store that BOOT_HANDSHAKE_ADDR points the
 *              Boot<->App handshake block at, so Uds.c can write the
 *              handover record on the host without touching 0x20006FE0.
 *-----------------------------------------------------------------------------
 */

#ifndef TEST_GLOBALS_H
#define TEST_GLOBALS_H

#include <stdint.h>

/*defined BEFORE Common/Boot_Handshake.h expands (whose #ifndef guard
keeps its own address when we are absent - the firmware build)*/
#define BOOT_HANDSHAKE_ADDR ((uintptr_t)g_testHandshake)

/*defined BEFORE Common/AppImageInfo.h expands: Fl_DepPump and
Boot_IsAppValid dereference the metadata pointer directly, so it must
land in process memory on the host*/
#define APP_IMAGE_INFO_ADDR ((uintptr_t)g_testAppImageInfo)

/*defined BEFORE Common/FlashDriverInfo.h expands: the RAM flash driver
download area is memcpy'd byte-exact by Fl (0x36 RAM path) and read back
through the same pointer (0x0202 RAM checksum, 0xFF02 header validation),
so it must land in process memory on the host*/
#define FLASH_DRIVER_BASE ((uintptr_t)g_testFlashDriver)

/*now the contract headers expand with the redirected base and give us
FLASH_DRIVER_AREA_SIZE (an absolute constant, base-independent) for the
emulated area*/
#include "FlashDriverInfo.h"

extern uint64_t g_testHandshake[4U];     /*32 bytes, 8-byte aligned*/
extern uint64_t g_testAppImageInfo[4U];  /*32 bytes, the metadata block*/
extern uint64_t g_testFlashDriver[FLASH_DRIVER_AREA_SIZE / 8U];
                                         /*the emulated driver RAM area*/

#endif /* TEST_GLOBALS_H */

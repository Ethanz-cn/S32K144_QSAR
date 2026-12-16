/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_globals.h
 * Description: Force-included into every test translation unit (gcc
 *              -include, see tests/CMakeLists.txt). Declares the process
 *              memory backing stores that the flash-address contract
 *              headers point at on the host, so the Boot/Fl logic can run
 *              against plain RAM:
 *                - BOOT_HANDSHAKE_ADDR       -> g_testHandshake (Uds.c
 *                  writes the flashing handover record there)
 *                - APP_SLOT_A/B_INFO_ADDR    -> g_testSlotInfo[0]/[1] (the
 *                  dual-slot AppImageInfo blocks, Common/AppSlots.h)
 *                - APP_STATUS_SECTOR_ADDR    -> g_testStatusSector (the 4KB
 *                  activation journal, Common/AppSlots.h)
 *                - FLASH_DRIVER_BASE         -> g_testFlashDriver (the RAM
 *                  flash driver download area, Common/FlashDriverInfo.h)
 *              The slot base/end RANGE values are physical constants and
 *              never redirect - the tests emulate flash at the physical
 *              addresses (see tests/test_fl.c).
 *-----------------------------------------------------------------------------
 */

#ifndef TEST_GLOBALS_H
#define TEST_GLOBALS_H

#include <stdint.h>

/*defined BEFORE Common/Boot_Handshake.h expands (whose #ifndef guard
keeps its own address when we are absent - the firmware build)*/
#define BOOT_HANDSHAKE_ADDR ((uintptr_t)g_testHandshake)

/*defined BEFORE Common/AppSlots.h expands: the two slot metadata blocks
must land in process memory on the host (AppSlots_Meta dereferences them,
Fl_DepPump / Boot_IsAppValid hash around them)*/
#define APP_SLOT_A_INFO_ADDR ((uintptr_t)g_testSlotInfo[0U])
#define APP_SLOT_B_INFO_ADDR ((uintptr_t)g_testSlotInfo[1U])

/*defined BEFORE Common/AppSlots.h expands: the activation journal is read
whole-sector by AppSlots_JournalRead and written through the stub flash
API by Fl's 0xFF01 commit*/
#define APP_STATUS_SECTOR_ADDR ((uintptr_t)g_testStatusSector)

/*defined BEFORE Common/FlashDriverInfo.h expands: the RAM flash driver
download area is memcpy'd byte-exact by Fl (0x36 RAM path) and read back
through the same pointer (0x0202 RAM checksum, 0xFF02 header validation),
so it must land in process memory on the host*/
#define FLASH_DRIVER_BASE ((uintptr_t)g_testFlashDriver)

/*now the contract headers expand with the redirected bases and give us
FLASH_DRIVER_AREA_SIZE / APP_STATUS_SECTOR_SIZE (absolute constants,
base-independent) for the emulated areas*/
#include "AppSlots.h"
#include "FlashDriverInfo.h"

extern uint64_t g_testHandshake[4U];     /*32 bytes, 8-byte aligned*/
extern uint64_t g_testSlotInfo[2U][4U];  /*2 x 32 bytes: the slot metadata blocks*/
extern uint64_t g_testStatusSector[APP_STATUS_SECTOR_SIZE / 8U];
                                         /*the 4KB activation journal sector*/
extern uint64_t g_testFlashDriver[FLASH_DRIVER_AREA_SIZE / 8U];
                                         /*the emulated driver RAM area*/

#endif /* TEST_GLOBALS_H */

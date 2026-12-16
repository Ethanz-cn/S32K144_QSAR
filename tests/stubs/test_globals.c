/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_globals.c
 * Description: Backing store for the redirected flash-address contracts
 *              (Boot<->App handshake block, dual-slot AppImageInfo blocks,
 *              activation journal sector, RAM flash driver area), see
 *              test_globals.h and tests/CMakeLists.txt.
 *-----------------------------------------------------------------------------
 */

#include "test_globals.h"

uint64_t g_testHandshake[4U] = {0U, 0U, 0U, 0U};
uint64_t g_testSlotInfo[2U][4U] = {{0U, 0U, 0U, 0U}, {0U, 0U, 0U, 0U}};
uint64_t g_testStatusSector[APP_STATUS_SECTOR_SIZE / 8U];
uint64_t g_testFlashDriver[FLASH_DRIVER_AREA_SIZE / 8U];

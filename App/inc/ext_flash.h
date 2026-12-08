/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: ext_flash.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Real external flash (W25Qxx on SPI) read/write interface for
 *              the application. Y yielding waits (osDelay) live HERE, at the
 *              App layer; Middleware/Hal/w25qxx.c stays a pure RTOS-free
 *              driver.
 *-----------------------------------------------------------------------------
 */

#ifndef EXT_FLASH_H
#define EXT_FLASH_H

#include "typedefs.h"

/*Blocking read, passthrough to the driver (SPI transfer time only)*/
Std_ReturnType ExtFlash_Read(uint32 addr, uint8* buf, uint16 len);

/*Destructive write: erases every 4KB sector covering [addr, addr+len),
then programs buf. Sectors NOT covered keep their content. The erase wait
yields 1ms per status poll, so the system keeps running during it*/
Std_ReturnType ExtFlash_Write(uint32 addr, const uint8* buf, uint16 len);

/*Erase one sector by number (0..2047 on W25Q64), yielding wait*/
Std_ReturnType ExtFlash_EraseSector(uint32 sectorIdx);

/*----calibration-style validation, debugger-driven test harness----*/

/* gW25qTestMode : 0 = idle, 1 = write test (erase+program pattern),
                   2 = read + verify test (auto-cleared after the job runs)
 gW25qTestResult: 0 = not run, 0xF1 = write pass, 0xF2 = read pass,
                 0xEn = failed at step n
 Test area: sector 1 (0x00010000). Read verifies against sW25qTestWriteBuf
 (re-armed with the canonical pattern after a reset)*/
extern volatile uint8_t gW25qTestMode;
extern volatile uint8_t gW25qTestResult;

void W25qxx_Test_MainFunction(void);

#endif

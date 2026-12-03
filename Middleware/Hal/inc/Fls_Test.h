/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Fls_Test.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation on the reserved test sector, driven by
 *              calibration-style switches settable from the debugger
 *-----------------------------------------------------------------------------
 */

#ifndef FLS_TEST_H
#define FLS_TEST_H

#include "typedefs.h"

/*Test area = Fls test/parameter region, see Documents/Memory_Map.md.
App must never touch anything outside this range*/
#define FLS_TEST_SECTOR_ADDR   0x0007C000UL
#define FLS_TEST_SECTOR_SIZE   4096UL
#define FLS_TEST_DATA_LEN      16UL

/*Calibration switches, edit from the debugger at runtime:
 gFlsTestMode : 0 = idle, 1 = erase + write test, 2 = read + verify test
                (auto-cleared after the job runs)
 gFlsTestResult: 0 = not run, 0xF1 = write pass, 0xF2 = read pass,
                0xEn = failed at step n*/
extern volatile uint8 gFlsTestMode;
extern volatile uint8 gFlsTestResult;

void Fls_Test_Write(void);
void Fls_Test_Read(void);
void Fls_Test_MainFunction(void);

#endif

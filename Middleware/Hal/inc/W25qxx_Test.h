/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: W25qxx_Test.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: W25Qxx SPI flash r/w validation, driven by calibration-style
 *              switches settable from the debugger (same pattern as Fls_Test)
 *-----------------------------------------------------------------------------
 */

#ifndef W25QXX_TEST_H
#define W25QXX_TEST_H

#include "typedefs.h"

/*Calibration switches, edit from the debugger at runtime:
 gW25qTestMode : 0 = idle, 1 = write test (erase+program pattern),
                 2 = read + verify test (auto-cleared after the job runs)
 gW25qTestResult: 0 = not run, 0xF1 = write pass, 0xF2 = read pass,
                 0xEn = failed at step n
 Write first, then Read verifies against the same expected pattern - also
 works across a power cycle (persistence check)*/
extern volatile uint8_t gW25qTestMode;
extern volatile uint8_t gW25qTestResult;

void W25qxx_Test_Write(void);
void W25qxx_Test_Read(void);
void W25qxx_Test_MainFunction(void);

#endif

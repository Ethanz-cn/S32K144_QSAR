/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Fls_Test.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation, driven by calibration-style switches
 *              settable from the debugger
 *-----------------------------------------------------------------------------
 */

#ifndef FLS_TEST_H
#define FLS_TEST_H

#include "typedefs.h"

/*Erase test target = the whole Boot region (sectors 0-15, 0x0-0xFFFF),
borrowed from the boot-update use case. WARNING: sector 0 also holds the
hardware Flash Configuration Field (FCF) at 0x400. After a successful
erase test the chip has no valid FCF until the boot image is reprogrammed
- the next reset then reads FSEC=0xFF (SECURED) and SWD is locked out
until an unlock/mass-erase recovery. For routine driver validation prefer
the reserved Fls test region 0x7C000-0x7FFFF (sectors 124-127).*/
#define FLS_TEST_BOOT_BASE     0x00000000UL
#define FLS_TEST_BOOT_LEN      0x00010000UL
#define FLS_TEST_SECTOR_SIZE   4096UL
#define FLS_TEST_BOOT_SECTORS  16UL

/*Transfer chunk per Fls job. Every Fls_Erase/Fls_Write/Fls_Read call only
REGISTERS a job in this MCAL driver - the work is done by Fls_MainFunction,
which must be pumped until the job leaves MEMIF_JOB_PENDING (there is no
synchronous completion path in this build)*/
#define FLS_TEST_CHUNK_LEN     256UL

/*Calibration switches, edit from the debugger at runtime:
 gFlsTestMode : 0 = idle, 1 = erase + blank-verify test, 2 = read test
                (auto-cleared after the job runs)
 gFlsTestResult: 0 = not run, 0xF1 = erase test pass, 0xF2 = read pass,
                0xE1 = erase job failed, 0xE2 = blank check failed,
                0xE3 = read job failed
 gFlsTestSector: sector/chunk the failure was detected in (informative)*/
extern volatile uint8  gFlsTestMode;
extern volatile uint8  gFlsTestResult;
extern volatile uint16 gFlsTestSector;

void Fls_Test_Write(void);
void Fls_Test_Read(void);
void Fls_Test_MainFunction(void);

#endif

/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: Fls_Test.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation, driven by calibration-style switches
 *              settable from the debugger. Runs inside the Boot: the Boot
 *              erases/programs the App region exactly like the real
 *              flashing session will.
 *-----------------------------------------------------------------------------
 */

#ifndef FLS_TEST_H
#define FLS_TEST_H

#include "typedefs.h"

/*Test area = the App image region 0x10000-0x7BFFF (sectors 16-123,
432KB). Running from the Boot while erasing/programming the App is safe:
the regions are physically separate, and after any reset the Boot always
comes back up - Boot_JumpToApp refuses blank/invalid App images and falls
back to flashing mode. NOTE: a successful erase test removes the App
image; reprogram it before expecting the App to run again. The Boot
region below is the Boot's own image - never a test target (the Boot
executes from it and the FCF at 0x400 must stay valid).*/
#define FLS_TEST_REGION_BASE    0x00010000UL
#define FLS_TEST_REGION_LEN     0x0006C000UL
#define FLS_TEST_REGION_SECTORS 108UL
#define FLS_TEST_SECTOR_SIZE    4096UL

#define FLS_TEST_BOOT_BASE      0x00000000UL
#define FLS_TEST_BOOT_LEN       0x00010000UL
#define FLS_TEST_BOOT_SECTORS   16UL

/*Transfer chunk per Fls job. Every Fls_Erase/Fls_Write/Fls_Read call only
REGISTERS a job in this MCAL driver - the work is done by Fls_MainFunction,
which must be pumped until the job leaves MEMIF_JOB_PENDING (there is no
synchronous completion path in this build)*/
#define FLS_TEST_CHUNK_LEN     256UL

/*Write granularity of this config (FlsSectorPageSize = FTFE program
phrase): write address must be 8-byte aligned, length must be a non-zero
multiple of 8 and fit the write buffer*/
#define FLS_TEST_WRITE_GRANULE 8UL

/*Calibration switches, edit from the debugger at runtime:
 gFlsTestMode : 0 = idle, 1 = erase App region + blank verify
                (108 sectors, blocks the boot loop several seconds),
                2 = read test region base, 3 = erase sector + write +
                read back (auto-cleared after the job runs)
 gFlsTestResult: 0 = not run, 0xF1 = erase test pass, 0xF2 = read pass,
                0xF3 = write test pass,
                0xE1 = erase job failed,      0xE2 = blank check failed,
                0xE3 = read job failed,       0xE4 = write-test erase failed,
                0xE5 = write job failed,      0xE6 = write verify failed,
                0xE7 = invalid write params (addr not 8-aligned / len 0 or
                       not multiple of 8 / len > buffer)
 gFlsTestSector: sector the failure was detected in (informative)

Write test parameters (hand-editable before setting gFlsTestMode = 3):
 gFlsTestWriteAddr  default = 0x10000, must be 8-byte aligned
 gFlsTestWriteLen   default = 256, multiple of 8, <= buffer size
 gFlsTestWriteBuf   default pattern (i ^ 0xA5), filled once at boot;
                    edit freely afterwards - the test programs the buffer
                    exactly as it currently is*/
extern volatile uint8  gFlsTestMode;
extern volatile uint8  gFlsTestResult;
extern volatile uint16 gFlsTestSector;
extern uint32  gFlsTestWriteAddr;
extern uint32  gFlsTestWriteLen;
extern uint8   gFlsTestWriteBuf[FLS_TEST_CHUNK_LEN];

void Fls_Test_Write(void);
void Fls_Test_Read(void);
void Fls_Test_MainFunction(void);

#endif

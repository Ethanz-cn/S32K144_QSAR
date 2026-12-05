/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: Fls_Test.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation, driven by calibration-style switches
 *              settable from the debugger. Runs inside the Boot. Erase
 *              test = erase the whole App region (108 sectors) and verify
 *              it reads back blank. Write test = erase one target sector,
 *              program the write buffer and read it back for comparison.
 *-----------------------------------------------------------------------------
 */

#include "Fls_Test.h"
#include "Fls.h"
#include <string.h>

volatile uint8  gFlsTestMode = 0U;
volatile uint8  gFlsTestResult = 0U;
volatile uint16 gFlsTestSector = 0U;

/*Write test parameters: default target = App region base (0x10000),
default pattern is filled once at boot; all hand-editable from the
debugger afterwards*/
uint32 gFlsTestWriteAddr = FLS_TEST_REGION_BASE;
uint32 gFlsTestWriteLen  = FLS_TEST_CHUNK_LEN;
uint8  gFlsTestWriteBuf[FLS_TEST_CHUNK_LEN];

/*R/W data as module-level statics: visible (and hand-editable) in the
debugger. Read loads flash into sFlsTestReadBuf (also used as scratch for
the blank verification after the erase burst and for the write-back
comparison)*/
static uint8 sFlsTestReadBuf[FLS_TEST_CHUNK_LEN];

/*Every Fls job (erase/write/read) only REGISTERS work in this MCAL driver;
Fls_MainFunction does the actual flash access. A registered job that is
never pumped leaves the driver MEMIF_BUSY and every further Fls_ call
returns E_NOT_OK. So: pump after EVERY job until it leaves PENDING.
Each MainFunction call completes one whole physical sector in synchronous
erase mode (sector flags = 0) and one 8-byte program phrase per write call
(MEMIF_MODE_SLOW, MaxWrite = 8), so a 256-byte write needs ~32 pumps; the
guard only bounds a future asynchronous configuration*/
#define FLS_TEST_WAIT_MAX   100000U

static boolean Fls_Test_WaitJob(void)
{
    uint32 guard;
    MemIf_JobResultType jobResult;

    for(guard = 0U; guard < FLS_TEST_WAIT_MAX; guard++)
    {
        jobResult = Fls_GetJobResult();
        if(MEMIF_JOB_PENDING != jobResult)
        {
            return (MEMIF_JOB_OK == jobResult) ? TRUE : FALSE;
        }
        Fls_MainFunction();
    }
    return FALSE;
}

/*Erase the sector containing gFlsTestWriteAddr, program gFlsTestWriteBuf
there and read it back for comparison. The driver blank-checks every page
before programming, so writing a non-erased area fails the job (0xE5) -
hence the automatic sector erase first.
Result: 0xF3 = pass, 0xE7 = invalid write params (address not 8-aligned /
length 0 or not multiple of 8 / length > buffer), 0xE4 = target sector
erase failed, 0xE5 = write job failed, 0xE6 = read-back verify failed*/
void Fls_Test_Write(void)
{
    uint32 sector;

    /*FTFE program phrase granularity checks (config: page size = 8) */
    if(((gFlsTestWriteAddr % FLS_TEST_WRITE_GRANULE) != 0UL) ||
       (gFlsTestWriteLen == 0UL) ||
       ((gFlsTestWriteLen % FLS_TEST_WRITE_GRANULE) != 0UL) ||
       (gFlsTestWriteLen > FLS_TEST_CHUNK_LEN))
    {
        gFlsTestResult = 0xE7U;
        return;
    }

    sector = gFlsTestWriteAddr / FLS_TEST_SECTOR_SIZE;

    /*write requires a blank area: erase the target sector first so the
    test is self-contained*/
    gFlsTestResult = 1U;
    gFlsTestSector = (uint16)sector;
    if((Fls_Erase(sector * FLS_TEST_SECTOR_SIZE, FLS_TEST_SECTOR_SIZE) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE4U;
        return;
    }

    /*program the buffer exactly as it currently is; pump MainFunction,
    the driver programs one 8-byte phrase per call in slow mode*/
    gFlsTestResult = 2U;
    if((Fls_Write(gFlsTestWriteAddr, gFlsTestWriteBuf, gFlsTestWriteLen) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE5U;
        return;
    }

    /*read back through the driver and compare byte by byte*/
    gFlsTestResult = 3U;
    if((Fls_Read(gFlsTestWriteAddr, sFlsTestReadBuf, gFlsTestWriteLen) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE) ||
       (memcmp(sFlsTestReadBuf, gFlsTestWriteBuf, gFlsTestWriteLen) != 0))
    {
        gFlsTestResult = 0xE6U;
        return;
    }

    gFlsTestResult = 0xF3U;
}

/*Read the App region base (0x10000) into sFlsTestReadBuf (informative
dump: all FF after a successful erase test, App code bytes otherwise).
Result: 0xF2 = read ok, 0xE3 = read job failed*/
void Fls_Test_Read(void)
{
    gFlsTestResult = 1U;
    if((Fls_Read(FLS_TEST_REGION_BASE, sFlsTestReadBuf, FLS_TEST_CHUNK_LEN) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE3U;
        return;
    }

    gFlsTestResult = 0xF2U;
}

/*Call from the boot main loop. Fls_Init is lazy so the test can also run
after a power cycle without touching the normal init path; the write
buffer gets its default pattern here, once - hand-edit it from the
debugger at any later time, every write test programs it as it currently
is. Set gFlsTestMode from the debugger; the request is consumed
edge-triggered. NOTE: an erase test blocks this loop for several seconds
(108 sector erases), the UDS main function cadence resumes afterwards*/
void Fls_Test_MainFunction(void)
{
    static boolean s_inited = FALSE;

    if(s_inited == FALSE)
    {
        uint32 i;

        Fls_Init(&Fls_Config);
        for(i = 0U; i < FLS_TEST_CHUNK_LEN; i++)
        {
            gFlsTestWriteBuf[i] = (uint8)(i ^ 0xA5U);
        }
        s_inited = TRUE;
    }

    switch(gFlsTestMode)
    {
        case 1U:
            gFlsTestMode = 0U;
            Fls_Test_Write();
            break;

        case 2U:
            gFlsTestMode = 0U;
            Fls_Test_Read();
            break;

        default:
            /*idle*/
            break;
    }
}

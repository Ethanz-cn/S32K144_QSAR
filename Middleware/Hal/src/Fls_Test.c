/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Fls_Test.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation, driven by calibration-style switches
 *              settable from the debugger. Erase test = erase the whole
 *              Boot region (16 sectors) and verify it reads back blank.
 *-----------------------------------------------------------------------------
 */

#include "Fls_Test.h"
#include "Fls.h"
#include <string.h>

volatile uint8  gFlsTestMode = 0U;
volatile uint8  gFlsTestResult = 0U;
volatile uint16 gFlsTestSector = 0U;

/*R/W data as module-level statics: visible (and hand-editable) in the
debugger. Read loads flash into sFlsTestReadBuf (also used as scratch for
the blank verification after the erase burst)*/
static uint8 sFlsTestReadBuf[FLS_TEST_CHUNK_LEN];

/*Every Fls job (erase/write/read) only REGISTERS work in this MCAL driver;
Fls_MainFunction does the actual flash access. A registered job that is
never pumped leaves the driver MEMIF_BUSY and every further Fls_ call
returns E_NOT_OK. So: pump after EVERY job until it leaves PENDING.
Each MainFunction call completes one whole physical sector in synchronous
erase mode (sector flags = 0), so the loop needs at least
(number of sectors + 1) iterations; the guard only bounds a future
asynchronous configuration*/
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

/*Erase the whole Boot region (16 sectors, 0x0-0xFFFF) and verify it reads
back all 0xFF. See Fls_Test.h: after this test the FCF at 0x400 is gone;
reprogram the boot image before the next reset.
Result: 0xF1 = pass, 0xE1 = erase job failed, 0xE2 = blank check failed
(gFlsTestSector = failing sector / chunk)*/
void Fls_Test_Write(void)
{
    uint32 addr;
    uint32 sector;
    uint32 i;
    boolean blank = TRUE;

    for(sector = 0U; sector < FLS_TEST_BOOT_SECTORS; sector++)
    {
        gFlsTestResult = 1U;
        gFlsTestSector = (uint16)sector;
        if((Fls_Erase(sector * FLS_TEST_SECTOR_SIZE, FLS_TEST_SECTOR_SIZE) != E_OK) ||
           (Fls_Test_WaitJob() != TRUE))
        {
            gFlsTestResult = 0xE1U;
            return;
        }
    }

    /*physical confirmation: the whole region must read back all 0xFF.
    Every Fls_Read registers a job too - pump it before inspecting the
    buffer, otherwise the stale buffer is compared (previous bug:
    unpumped read kept the driver BUSY and failed everything afterwards)*/
    gFlsTestResult = 2U;
    for(addr = FLS_TEST_BOOT_BASE; addr < (FLS_TEST_BOOT_BASE + FLS_TEST_BOOT_LEN); addr += FLS_TEST_CHUNK_LEN)
    {
        gFlsTestSector = (uint16)(addr / FLS_TEST_SECTOR_SIZE);
        if((Fls_Read(addr, sFlsTestReadBuf, FLS_TEST_CHUNK_LEN) != E_OK) ||
           (Fls_Test_WaitJob() != TRUE))
        {
            gFlsTestResult = 0xE2U;
            return;
        }
        for(i = 0U; i < FLS_TEST_CHUNK_LEN; i++)
        {
            if(sFlsTestReadBuf[i] != 0xFFU)
            {
                gFlsTestResult = 0xE2U;
                return;
            }
        }
    }

    gFlsTestResult = 0xF1U;
}

/*Read the Boot base into sFlsTestReadBuf (informative dump: all FF after
a successful erase test, Boot code bytes otherwise).
Result: 0xF2 = read ok, 0xE3 = read job failed*/
void Fls_Test_Read(void)
{
    gFlsTestResult = 1U;
    if((Fls_Read(FLS_TEST_BOOT_BASE, sFlsTestReadBuf, FLS_TEST_CHUNK_LEN) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE3U;
        return;
    }

    gFlsTestResult = 0xF2U;
}

/*Call periodically. Fls_Init is lazy so the test can also run after a power
cycle without touching the normal init path. Set gFlsTestMode from the
debugger; the request is consumed edge-triggered*/
void Fls_Test_MainFunction(void)
{
    static boolean s_inited = FALSE;

    if(s_inited == FALSE)
    {
        Fls_Init(&Fls_Config);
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

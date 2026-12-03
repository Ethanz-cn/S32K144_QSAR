/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Fls_Test.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: MCAL Fls validation on the reserved test sector, driven by
 *              calibration-style switches settable from the debugger
 *-----------------------------------------------------------------------------
 */

#include "Fls_Test.h"
#include "Fls.h"
#include <string.h>

volatile uint8 gFlsTestMode = 0U;
volatile uint8 gFlsTestResult = 0U;

/*Sectors are configured synchronous (asynch=false): Fls_Erase/Fls_Write
complete inside the call. Pump MainFunction only if PENDING, bounded, in
case a future config switches the test sector to asynchronous*/
#define FLS_TEST_WAIT_MAX   100000U

static boolean Fls_Test_WaitJob(void)
{
    uint32 guard;

    for(guard = 0U; guard < FLS_TEST_WAIT_MAX; guard++)
    {
        if(MEMIF_JOB_PENDING != Fls_GetJobResult())
        {
            return (MEMIF_JOB_OK == Fls_GetJobResult()) ? TRUE : FALSE;
        }
        Fls_MainFunction();
    }
    return FALSE;
}

/*Expected pattern at the sector start, identical for write and read so a
write can be verified later, even after a power cycle*/
static void Fls_Test_ExpectedPattern(uint8 buf[])
{
    uint8 i;

    for(i = 0U; i < FLS_TEST_DATA_LEN; i++)
    {
        buf[i] = (uint8)(0xA0U + i);
    }
}

/*Erase the test sector and program the known pattern.
Result: 0xF1 = pass, 0xE1 = erase failed, 0xE2 = write failed*/
void Fls_Test_Write(void)
{
    uint8 writeBuf[FLS_TEST_DATA_LEN];

    gFlsTestResult = 1U;
    if((Fls_Erase(FLS_TEST_SECTOR_ADDR, FLS_TEST_SECTOR_SIZE) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE1U;
        return;
    }

    gFlsTestResult = 2U;
    Fls_Test_ExpectedPattern(writeBuf);
    if((Fls_Write(FLS_TEST_SECTOR_ADDR, writeBuf, FLS_TEST_DATA_LEN) != E_OK) ||
       (Fls_Test_WaitJob() != TRUE))
    {
        gFlsTestResult = 0xE2U;
        return;
    }

    gFlsTestResult = 0xF1U;
}

/*Read back the sector start and verify against the expected pattern.
Result: 0xF2 = pass, 0xE3 = read failed, 0xE4 = content mismatch*/
void Fls_Test_Read(void)
{
    uint8 writeBuf[FLS_TEST_DATA_LEN];
    uint8 readBuf[FLS_TEST_DATA_LEN];

    gFlsTestResult = 1U;
    if(Fls_Read(FLS_TEST_SECTOR_ADDR, readBuf, FLS_TEST_DATA_LEN) != E_OK)
    {
        gFlsTestResult = 0xE3U;
        return;
    }

    gFlsTestResult = 2U;
    Fls_Test_ExpectedPattern(writeBuf);
    gFlsTestResult = (memcmp(writeBuf, readBuf, FLS_TEST_DATA_LEN) == 0) ? 0xF2U : 0xE4U;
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

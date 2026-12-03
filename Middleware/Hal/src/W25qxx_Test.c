/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: W25qxx_Test.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: W25Qxx SPI flash r/w validation, driven by calibration-style
 *              switches settable from the debugger (same pattern as Fls_Test)
 *-----------------------------------------------------------------------------
 */

#include "W25qxx_Test.h"
#include "w25qxx.h"

volatile uint8_t gW25qTestMode = 0U;
volatile uint8_t gW25qTestResult = 0U;

/*Test area = sector 1 (0x00010000), away from future parameter storage.
W25QXX_Write performs the sector read-modify-write+erase internally*/
#define W25QXX_TEST_ADDR   0x00010000UL
#define W25QXX_TEST_LEN    32U

/*Expected pattern at the test address, identical for write and read so a
write can be verified later, even after a power cycle*/
static void W25qxx_Test_ExpectedPattern(uint8_t buf[])
{
    uint8_t i;

    for(i = 0U; i < W25QXX_TEST_LEN; i++)
    {
        buf[i] = (uint8_t)(0x50U + i);
    }
}

/*Erase+program the pattern via the W25Qxx driver (RMW inside).
Result: 0xF1 = pass, 0xE1 = wrong ID, 0xE2 = write failed*/
void W25qxx_Test_Write(void)
{
    uint8_t writeBuf[W25QXX_TEST_LEN];

    gW25qTestResult = 1U;
    if(W25QXX_ReadID() != W25Q64)
    {
        gW25qTestResult = 0xE1U;
        return;
    }

    gW25qTestResult = 2U;
    W25qxx_Test_ExpectedPattern(writeBuf);
    W25QXX_Write(writeBuf, W25QXX_TEST_ADDR, W25QXX_TEST_LEN);

    gW25qTestResult = 0xF1U;
}

/*Read back and verify against the expected pattern.
Result: 0xF2 = pass, 0xE3 = read failed, 0xE4 = content mismatch*/
void W25qxx_Test_Read(void)
{
    uint8_t writeBuf[W25QXX_TEST_LEN];
    uint8_t readBuf[W25QXX_TEST_LEN];
    uint8_t i;

    gW25qTestResult = 1U;
    W25QXX_Read(readBuf, W25QXX_TEST_ADDR, W25QXX_TEST_LEN);

    gW25qTestResult = 2U;
    W25qxx_Test_ExpectedPattern(writeBuf);
    for(i = 0U; i < W25QXX_TEST_LEN; i++)
    {
        if(readBuf[i] != writeBuf[i])
        {
            gW25qTestResult = 0xE4U;
            return;
        }
    }

    gW25qTestResult = 0xF2U;
}

/*Call periodically (10ms task); idle while gW25qTestMode is 0. Set the
mode from the debugger, the request is consumed edge-triggered*/
void W25qxx_Test_MainFunction(void)
{
    switch(gW25qTestMode)
    {
        case 1U:
            gW25qTestMode = 0U;
            W25qxx_Test_Write();
            break;

        case 2U:
            gW25qTestMode = 0U;
            W25qxx_Test_Read();
            break;

        default:
            /*idle*/
            break;
    }
}

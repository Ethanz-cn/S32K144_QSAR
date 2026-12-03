/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: ext_flash.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Real external flash (W25Qxx on SPI) read/write interface for
 *              the application. Y yielding waits (osDelay) live HERE, at the
 *              App layer; Middleware/Hal/w25qxx.c stays a pure RTOS-free
 *              driver.
 *-----------------------------------------------------------------------------
 */

#include "ext_flash.h"
#include "w25qxx.h"
#include "cmsis_os.h"

/*Yielding busy-wait: poll the W25Qxx status register once per tick instead
of hammering the SPI bus in a tight loop, so lower-priority tasks keep
running during sector erases (typ 45ms, max 400ms). Bounded against a
broken/absent chip*/
#define EXTFLASH_WAIT_READY_MAX   1000U   /*ticks of 1ms*/

static Std_ReturnType ExtFlash_WaitReady(void)
{
    uint16_t guard;

    for(guard = 0U; guard < EXTFLASH_WAIT_READY_MAX; guard++)
    {
        if((W25QXX_ReadSR(1) & WIP_Flag) == 0U)
        {
            return E_OK;
        }
        osDelay(1U);
    }
    return E_NOT_OK;
}

Std_ReturnType ExtFlash_Read(uint32 addr, uint8* buf, uint16 len)
{
    if((buf == NULL_PTR) || (len == 0U))
    {
        return E_NOT_OK;
    }
    W25QXX_Read(buf, addr, len);
    return E_OK;
}

/*Erase one sector by number, yielding wait*/
Std_ReturnType ExtFlash_EraseSector(uint32 sectorIdx)
{
    W25QXX_Erase_Sector_NoWait(sectorIdx);
    return ExtFlash_WaitReady();
}

/*Destructive write: erase every 4KB sector covering [addr, addr+len), then
program. Uses the driver page primitives (W25QXX_Write_NoCheck); its per
page internal busy waits are short (typ 0.4ms, max 3ms) and stay blocking*/
Std_ReturnType ExtFlash_Write(uint32 addr, const uint8* buf, uint16 len)
{
    uint32 firstSector = addr / 4096UL;
    uint32 lastSector = (addr + (uint32)len - 1UL) / 4096UL;
    uint32 sector;

    if((buf == NULL_PTR) || (len == 0U) ||
       ((addr + (uint32)len) > (4096UL * 2048UL)))
    {
        return E_NOT_OK;
    }

    for(sector = firstSector; sector <= lastSector; sector++)
    {
        Std_ReturnType ret = ExtFlash_EraseSector(sector);
        if(ret != E_OK)
        {
            return ret;
        }
    }

    W25QXX_Write_NoCheck((uint8*)buf, addr, len);
    return E_OK;
}

/*--------------------calibration-style validation--------------------*/

/*Test area = sector 1 (0x00010000), away from future parameter storage*/
#define W25QXX_TEST_ADDR   0x00010000UL
#define W25QXX_TEST_LEN    32U

volatile uint8_t gW25qTestMode = 0U;
volatile uint8_t gW25qTestResult = 0U;

/*R/W data as module-level statics: visible (and hand-editable) in the
debugger. Write programs sW25qTestWriteBuf content; Read loads flash into
sW25qTestReadBuf and verifies it against sW25qTestWriteBuf (re-armed with
the canonical pattern after a reset, see PrepareWriteData)*/
static uint8_t sW25qTestWriteBuf[W25QXX_TEST_LEN];
static uint8_t sW25qTestReadBuf[W25QXX_TEST_LEN];

static void W25qxx_Test_PrepareWriteData(void)
{
    uint8_t i;
    boolean all_zero = TRUE;

    for(i = 0U; i < W25QXX_TEST_LEN; i++)
    {
        if(sW25qTestWriteBuf[i] != 0U)
        {
            all_zero = FALSE;
            break;
        }
    }

    if(all_zero == TRUE)
    {
        for(i = 0U; i < W25QXX_TEST_LEN; i++)
        {
            sW25qTestWriteBuf[i] = (uint8_t)(0x50U + i);
        }
    }
}

/*Write test: erase + program through the real ExtFlash interface.
Result: 0xF1 = pass, 0xE1 = wrong ID, 0xE2 = write failed*/
static void W25qxx_Test_Write(void)
{
    gW25qTestResult = 1U;
    if(W25QXX_ReadID() != W25Q64)
    {
        gW25qTestResult = 0xE1U;
        return;
    }

    gW25qTestResult = 2U;
    W25qxx_Test_PrepareWriteData();
    if(ExtFlash_Write(W25QXX_TEST_ADDR, sW25qTestWriteBuf, W25QXX_TEST_LEN) != E_OK)
    {
        gW25qTestResult = 0xE2U;
        return;
    }

    gW25qTestResult = 0xF1U;
}

/*Read test: load through the real ExtFlash interface and verify against
sW25qTestWriteBuf (empty buffer = pure read, no verification).
Result: 0xF2 = pass, 0xE3 = read failed, 0xE4 = content mismatch*/
static void W25qxx_Test_Read(void)
{
    uint8_t i;
    boolean verify = FALSE;
    boolean match = TRUE;

    gW25qTestResult = 1U;
    if(ExtFlash_Read(W25QXX_TEST_ADDR, sW25qTestReadBuf, W25QXX_TEST_LEN) != E_OK)
    {
        gW25qTestResult = 0xE3U;
        return;
    }

    gW25qTestResult = 2U;
    for(i = 0U; i < W25QXX_TEST_LEN; i++)
    {
        if(sW25qTestWriteBuf[i] != 0U)
        {
            verify = TRUE;
            break;
        }
    }

    if(verify == TRUE)
    {
        for(i = 0U; i < W25QXX_TEST_LEN; i++)
        {
            if(sW25qTestReadBuf[i] != sW25qTestWriteBuf[i])
            {
                gW25qTestResult = 0xE4U;
                return;
            }
        }
        gW25qTestResult = 0xF2U;
    }
    else
    {
        /*pure read: flash content now visible in sW25qTestReadBuf*/
        gW25qTestResult = 0xF2U;
    }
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

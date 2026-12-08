/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: FlashDriver
 * FileName: fls_driver.c
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: Downloadable RAM flash driver image (the only translation
 *              unit of the S32K144_FlashDriver.elf build, Boot/FlashDriver).
 *              Wraps the MCAL
 *              Fls module behind the Common/FlsDrv_Api.h table so the
 *              Boot download state machine (Boot/src/Fl.c) can bind it via
 *              Fl_BindDriver once the tester has downloaded and started it
 *              (routine 0xFF02). Linked at the fixed SRAM_L address
 *              FLASH_DRIVER_BASE - VMA=LMA with no startup code: the
 *              downloaded bytes ARE the running image, so init clears the
 *              driver .bss explicitly before Fls_Init (the Boot startup
 *              never touches this RAM).
 *
 *              Erase/write run as polled Fls jobs whose tight inner loops
 *              execute from the RAM AC copy (.acfls_code_rom loaded to the
 *              fixed slots FLASH_DRIVER_AC_ERASE_ADDR/WRITE_ADDR at job
 *              start, see the linker script) - never from the busy flash
 *              bank. read is pumped synchronous (CRC verification calls it
 *              per chunk).
 *-----------------------------------------------------------------------------
 */

#include "Fls.h"
#include "fls_driver.h"

/*Driver .bss boundaries (linker script). The MCAL Fls state machine is all
zero-initialized statics, so clearing this range at start replaces the
startup code a normal image would have.*/
extern uint32 __FLDRV_BSS_START[];
extern uint32 __FLDRV_BSS_END[];

extern CONST( Fls_ConfigType, FLS_CONST ) Fls_Config;   /*Fls_PBcfg.c*/

static void FlsDrv_ClearBss(void)
{
    uint32* p = __FLDRV_BSS_START;

    while(p < __FLDRV_BSS_END)
    {
        *p = 0U;
        p++;
    }
}

/*---- flash backend wrappers (Common/FlsDrv_Api.h) ---------------------
Same bodies the resident backend used in the Boot image - they live here
now, inside the downloadable driver. ----*/

static Std_ReturnType FlsDrv_Init(void)
{
    FlsDrv_ClearBss();
    Fls_Init(&Fls_Config);
    return E_OK;
}

static Std_ReturnType FlsDrv_Erase(uint32 addr, uint32 len)
{
    return Fls_Erase((Fls_AddressType)addr, (Fls_LengthType)len);
}

static Std_ReturnType FlsDrv_Write(uint32 addr, const uint8* src, uint32 len)
{
    return Fls_Write((Fls_AddressType)addr, (const uint8*)src, (Fls_LengthType)len);
}

/*synchronous read contract: start the job and pump it to completion
(reads are fast - no tester interaction is needed inside this loop)*/
static Std_ReturnType FlsDrv_Read(uint32 addr, uint8* dst, uint32 len)
{
    Std_ReturnType result = Fls_Read((Fls_AddressType)addr, dst, (Fls_LengthType)len);

    if(result == E_OK)
    {
        while(Fls_GetJobResult() == MEMIF_JOB_PENDING)
        {
            Fls_MainFunction();
        }
        result = (Fls_GetJobResult() == MEMIF_JOB_OK) ? E_OK : E_NOT_OK;
    }
    return result;
}

static void FlsDrv_MainFunction(void)
{
    Fls_MainFunction();
}

static FlsDrv_JobResultType FlsDrv_GetJobResult(void)
{
    MemIf_JobResultType result = Fls_GetJobResult();

    switch(result)
    {
        case MEMIF_JOB_OK:
            return FLSDRV_JOB_OK;
        case MEMIF_JOB_PENDING:            /*MEMIF_BUSY is the same code*/
            return FLSDRV_JOB_PENDING;
        default:
            return FLSDRV_JOB_FAILED;
    }
}

static void FlsDrv_Cancel(void)
{
    Fls_Cancel();
}

/*The API table lives in the driver's .rodata; the fixed-offset reference
(FLASH_DRIVER_APIREF_OFFSET) is what the Boot reads at 0xFF02. The
function pointers are link-time addresses inside this RAM image - valid
as soon as the download has landed byte-exact at FLASH_DRIVER_BASE.*/
const FlsDrv_ApiType gFlashDriverApi =
{
    FlsDrv_Init,
    FlsDrv_Erase,
    FlsDrv_Write,
    FlsDrv_Read,
    FlsDrv_MainFunction,
    FlsDrv_GetJobResult,
    FlsDrv_Cancel
};

/*Fixed-layout header at FLASH_DRIVER_BASE (Common/FlashDriverInfo.h):
crc32 and imageSize carry the patch sentinel here - cmake/scripts/patch_crc.py
(mode "driver") rewrites both after the link, never by hand.*/
const FlashDriverInfoType gFlashDriverInfo
    __attribute__((section(".flhdr"), used)) =
{
    FLASH_DRIVER_MAGIC,        /*magic "FLDR"*/
    FLASH_DRIVER_VERSION,      /*contract layout version*/
    0U,                        /*reserved0*/
    FLASH_DRIVER_CRC_PATCH_ME, /*crc32 - patched post-build, never by hand*/
    0U,                        /*imageSize - patched post-build*/
    {0U, 0U, 0U}               /*reserved*/
};

const FlashDriver_ApiRefType gFlashDriverApiRef
    __attribute__((section(".flhdr_apiref"), used)) =
{
    &gFlashDriverApi
};

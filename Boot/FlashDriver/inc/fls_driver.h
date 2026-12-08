/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: FlashDriver
 * FileName: fls_driver.h
 * Author: Ethan_z
 * CreateDate: 2026-12-08
 * Description: Exported objects of the downloadable RAM flash driver image
 *              (S32K144_FlashDriver.elf, linked at FLASH_DRIVER_BASE in
 *              SRAM_L). The flashing contract itself - header layout, area
 *              addresses, patch sentinels, API table reference offset -
 *              lives in Common/FlashDriverInfo.h; this header only types
 *              the fixed-location exports the Boot reads at 0xFF02.
 *-----------------------------------------------------------------------------
 */

#ifndef FLS_DRIVER_H
#define FLS_DRIVER_H

#include "FlsDrv_Api.h"
#include "FlashDriverInfo.h"

/*API table (in the driver's .rodata) the Boot binds via Fl_BindDriver
after the downloaded image has been validated and started*/
extern const FlsDrv_ApiType gFlashDriverApi;

/*Fixed-layout header, section .flhdr at FLASH_DRIVER_BASE, and the API
table reference, section .flhdr_apiref at BASE + FLASH_DRIVER_APIREF_OFFSET.
Both are unreferenced from the driver's own code paths and forced into the
image by the linker script KEEP() - never dropped by --gc-sections. crc32
and imageSize carry the patch sentinels (rewritten post-build by
cmake/scripts/patch_crc.py, mode "driver").*/
extern const FlashDriverInfoType gFlashDriverInfo;
extern const FlashDriver_ApiRefType gFlashDriverApiRef;

#endif /* FLS_DRIVER_H */

/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: FlashDriverInfo.h
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: Downloadable flash driver contract, shared by the driver
 *              image (Boot/FlashDriver/src/fls_driver.c), the Boot download
 *              manager (Boot/src/Fl.c) and the post-build patcher
 *              (cmake/scripts/patch_crc.py, mode "driver"). The driver is
 *              a separate image linked at a fixed SRAM_L address; the
 *              tester downloads it through 0x34/0x36/0x37, the Boot
 *              validates the fixed-layout header + whole-image CRC and
 *              binds its API table via Fl_BindDriver (routine 0xFF02).
 *-----------------------------------------------------------------------------
 */

#ifndef FLASH_DRIVER_INFO_H
#define FLASH_DRIVER_INFO_H

#include "typedefs.h"
#include "FlsDrv_Api.h"

/*Driver execution area: SRAM_L above the Boot vector copy and .data
(0x1FFF8424). SRAM_L has its own RAM controller on S32K144, so both the
driver code and the Fls AC spin loops stay fetchable while the flash bank
is busy. The Boot places no symbols there; the App re-owns the RAM after
the jump.*/

#ifndef FLASH_DRIVER_BASE
#define FLASH_DRIVER_BASE     (0x1FFF8800UL)
#endif
/*physical address constant - the host test suite redirects
FLASH_DRIVER_BASE into process memory, but the patcher must always mean
the physical location*/
#define FLASH_DRIVER_BASE_PHYS (0x1FFF8800UL)
/*area size is a constant of its own (NOT derived from the redirectable
FLASH_DRIVER_BASE), the end address derives from the effective base*/
#define FLASH_DRIVER_AREA_SIZE (0x4000UL)  /*16KB*/
#define FLASH_DRIVER_END      (FLASH_DRIVER_BASE + FLASH_DRIVER_AREA_SIZE)

/*Dedicated Fls AC load slots at the top of SRAM_L (FlsAcErase/FlsAcWrite
in Fls_PBcfg.c). Outside the driver area, wiped by Fls_UnloadAc between
jobs - nothing else may live there.*/
#define FLASH_DRIVER_AC_ERASE_ADDR (0x1FFFD000UL)
#define FLASH_DRIVER_AC_WRITE_ADDR (0x1FFFD100UL)

/*Fixed-layout 32-byte header at FLASH_DRIVER_BASE. The field offsets are
the patch_crc.py contract (see FLASH_DRIVER_INFO_*_OFFSET below) - do not
reorder the uint32 fields.*/
#define FLASH_DRIVER_MAGIC       (0x52444C46UL)  /*"FLDR", little-endian word*/
#define FLASH_DRIVER_VERSION     (0x0001UL)
/*Sentinel the linker emits; patch_crc.py replaces it with the real CRC
(same rationale as APP_IMAGE_CRC_PATCH_ME).*/
#define FLASH_DRIVER_CRC_PATCH_ME (0x50415443UL)  /*"PATC"*/

typedef struct
{
    uint32 magic;      /*FLASH_DRIVER_MAGIC, otherwise the Boot refuses*/
    uint32 version;    /*FLASH_DRIVER_VERSION*/
    uint32 reserved0;  /*kept zero (no link-time-constant fields in C - the
                       imageBase sanity is unnecessary: the Boot routed the
                       download by address already, magic + CRC carry the rest)*/
    uint32 crc32;      /*@0x0C: CRC-32 over [BASE+32, BASE+imageSize), patched post-build*/
    uint32 imageSize;  /*@0x10: total downloaded extent in bytes, patched post-build*/
    uint32 reserved[3];
} FlashDriverInfoType; /*32 bytes - the Boot checks received == imageSize at 0xFF02*/

/*Fixed offsets into FlashDriverInfoType (uint32 fields - identical on the
target and in the host tests, unlike pointer members).*/
#define FLASH_DRIVER_INFO_SIZE       (0x20UL)
#define FLASH_DRIVER_INFO_CRC_OFFSET (0x0CUL)
#define FLASH_DRIVER_INFO_SIZE_OFFSET (0x10UL)

/*API table reference directly behind the header, at a FIXED offset. The
pointer has the natural width of the consuming build (4B target, 8B host
tests), which is why it lives outside the uint32 header: the driver
exports it, the Boot reads it once at 0xFF02 and never patches it.*/
#define FLASH_DRIVER_APIREF_OFFSET (FLASH_DRIVER_INFO_SIZE)

/*the field offsets above are the patch_crc.py byte contract - a widened
uint32 (unsigned long on LP64 hosts) must fail the build here, not the
0xFF02 validation on the target*/
_Static_assert(sizeof(FlashDriverInfoType) == FLASH_DRIVER_INFO_SIZE,
               "FlashDriverInfoType must stay 32 bytes (check typedefs.h uint32)");

typedef struct
{
    const FlsDrv_ApiType* api;   /*points into the driver's own .rodata*/
} FlashDriver_ApiRefType;

/*A driver image smaller than this cannot hold header + api ref + code -
rejected at download request without further parsing.*/
#define FLASH_DRIVER_MIN_IMAGE (0x100UL)

#endif /* FLASH_DRIVER_INFO_H */

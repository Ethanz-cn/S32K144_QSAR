/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: AppImageInfo.h
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: App image metadata contract, fixed block at the end of the
 *              App region. The Boot validates the image against it (magic +
 *              whole-image CRC) before jumping; the crc32 word is patched by
 *              cmake/scripts/patch_crc.py AFTER the link (post-build), so it
 *              must never be initialized to anything but the patch sentinel.
 *-----------------------------------------------------------------------------
 */

#ifndef APP_IMAGE_INFO_H
#define APP_IMAGE_INFO_H

#include "typedefs.h"

/*App flash region: sectors 16..123 of the 512KB PFlash (Boot owns 0..15).*/
#define APP_IMAGE_BASE        (0x00010000UL)
#define APP_IMAGE_END         (0x0007C000UL)
/*Metadata block = last 32 bytes of the App region, below the Fls parameter
sectors (124..127). CRC covers [APP_IMAGE_BASE, APP_IMAGE_INFO_ADDR).*/
#ifndef APP_IMAGE_INFO_ADDR
#define APP_IMAGE_INFO_ADDR   (0x0007BFE0UL)
#endif
/*physical address constant - the host test suite redirects
APP_IMAGE_INFO_ADDR into process memory, but the CRC range and the
metadata imageEnd field must always mean the physical location*/
#define APP_IMAGE_INFO_ADDR_PHYS (0x0007BFE0UL)
#define APP_IMAGE_INFO_SIZE   (0x20UL)

#define APP_IMAGE_MAGIC       (0x4D495041UL)  /*"APIM", little-endian word*/
#define APP_IMAGE_VERSION     (0x0001UL)
/*Sentinel the linker emits; patch_crc.py replaces it with the real CRC.
0xFFFFFFFF would also survive a failed patch as "erased" - rejected anyway
because the computed CRC of the image cannot equal the erased pattern by
construction (final XOR makes an all-data CRC of 0xFFFFFFFF impossible).*/
#define APP_IMAGE_CRC_PATCH_ME (0x50415443UL)  /*"PATC"*/

typedef struct
{
    uint32 magic;      /*APP_IMAGE_MAGIC, otherwise the Boot refuses*/
    uint32 version;    /*APP_IMAGE_VERSION*/
    uint32 imageEnd;   /*must equal APP_IMAGE_INFO_ADDR (sanity)*/
    uint32 crc32;      /*CRC-32 over [APP_IMAGE_BASE, APP_IMAGE_INFO_ADDR)*/
    uint32 reserved[3];
} AppImageInfoType;

/*the block is addressed/crc-patched at fixed byte offsets (patch_crc.py) -
a widened uint32 (unsigned long on LP64 hosts) must fail the build here*/
_Static_assert(sizeof(AppImageInfoType) <= APP_IMAGE_INFO_SIZE,
               "AppImageInfoType must fit the 32-byte metadata block (check typedefs.h uint32)");

#endif /* APP_IMAGE_INFO_H */

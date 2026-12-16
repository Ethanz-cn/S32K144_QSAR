/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: AppImageInfo.h
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: App image metadata contract (v2, dual-slot), fixed 32-byte
 *              block at the end of EACH App slot (see Common/AppSlots.h for
 *              the slot addresses). The Boot validates an image against its
 *              block (magic + version + imageEnd + metaCrc, then the
 *              whole-image CRC) before jumping; the crc32 / imageEnd /
 *              buildTime words are patched by cmake/scripts/patch_crc.py
 *              AFTER the link (post-build, per slot), so they must never be
 *              initialized to anything but their patch sentinels - that is
 *              what lets image_info.c compile ONCE and link into BOTH slot
 *              images (S32K144_QSAR_A/B). metaCrc protects the block itself
 *              (CRC over its first 20 bytes, i.e. everything up to and
 *              including buildTime); reserved stays erased.
 *-----------------------------------------------------------------------------
 */

#ifndef APP_IMAGE_INFO_H
#define APP_IMAGE_INFO_H

#include "typedefs.h"

#define APP_IMAGE_MAGIC       (0x4D495041UL)  /*"APIM", little-endian word*/
#define APP_IMAGE_VERSION     (0x0002UL)      /*v2: dual-slot layout, +buildTime +metaCrc*/

/*Sentinels the linker emits; patch_crc.py replaces them with the real values
post-build (0xFFFFFFFF would also survive a failed patch as "erased" - the
metadata check rejects it because version/imageEnd/metaCrc cannot validate).
A CRC sentinel is safe on its own: the final XOR makes an all-data CRC of
0xFFFFFFFF impossible, but distinct ASCII sentinels make a failed patch
obvious in a hex dump instead of silent.*/
#define APP_IMAGE_CRC_PATCH_ME   (0x50415443UL)  /*"PATC" - whole-image CRC*/
#define APP_IMAGE_END_PATCH_ME   (0x444E4531UL)  /*"1END" - slot info address*/
#define APP_IMAGE_TIME_PATCH_ME  (0x454D4954UL)  /*"TIME" - git HEAD epoch*/

typedef struct
{
    uint32 magic;      /*@0x00: APP_IMAGE_MAGIC, otherwise the Boot refuses*/
    uint32 version;    /*@0x04: APP_IMAGE_VERSION*/
    uint32 imageEnd;   /*@0x08: this slot's info address (sanity: names the
                          end of the CRC-covered image), patched per slot*/
    uint32 crc32;      /*@0x0C: CRC-32 over [slotBase, slotInfoAddr), patched
                          post-build - the info block itself is NOT covered
                          (metaCrc protects it instead)*/
    uint32 buildTime;  /*@0x10: git HEAD commit epoch in seconds (uint32 fits
                          until 2106), patched post-build - the Boot uses it
                          as the last-known-newest fallback when the journal
                          is lost, the tester shows it in 31 FF03*/
    uint32 metaCrc;    /*@0x14: CRC-32 over this block's first 20 bytes
                          (magic..buildTime), patched post-build LAST so it
                          covers the other patched fields*/
    uint32 reserved[2];/*@0x18: left erased*/
} AppImageInfoType;

/*Fixed field offsets - the patch_crc.py byte contract (do not reorder the
uint32 fields).*/
#define APP_IMAGE_INFO_SIZE          (0x20UL)
#define APP_IMAGE_INFO_OFF_IMAGEEND  (0x08UL)
#define APP_IMAGE_INFO_OFF_CRC       (0x0CUL)
#define APP_IMAGE_INFO_OFF_BUILDTIME (0x10UL)
#define APP_IMAGE_INFO_OFF_METACRC   (0x14UL)
/*metaCrc input extent: magic + version + imageEnd + crc32 + buildTime*/
#define APP_IMAGE_META_CRC_LEN       (0x14UL)

/*the block is addressed/crc-patched at fixed byte offsets (patch_crc.py) -
a widened uint32 (unsigned long on LP64 hosts) must fail the build here*/
_Static_assert(sizeof(AppImageInfoType) <= APP_IMAGE_INFO_SIZE,
               "AppImageInfoType must fit the 32-byte metadata block (check typedefs.h uint32)");

#endif /* APP_IMAGE_INFO_H */

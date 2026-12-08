/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: image_info.c
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: App image metadata block, linked at the fixed address
 *              APP_IMAGE_INFO_ADDR (0x7BFE0, last 32 bytes of the App
 *              region) through the .imageinfo section - see the App linker
 *              script. The Boot validates magic + whole-image CRC from this
 *              block before jumping. The crc32 field carries the PATC
 *              sentinel at build time; cmake/scripts/patch_crc.py rewrites
 *              it with the CRC over [0x10000, 0x7BFE0) after the link.
 *-----------------------------------------------------------------------------
 */

#include "AppImageInfo.h"

const AppImageInfoType gAppImageInfo
    __attribute__((section(".imageinfo"), used)) =
{
    APP_IMAGE_MAGIC,           /*magic "APIM"*/
    APP_IMAGE_VERSION,         /*metadata layout version*/
    APP_IMAGE_INFO_ADDR,       /*imageEnd sanity (must equal the block addr)*/
    APP_IMAGE_CRC_PATCH_ME,    /*crc32 - patched post-build, never by hand*/
    {0U, 0U, 0U}               /*reserved*/
};

/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: image_info.c
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: App image metadata block (Common/AppImageInfo.h v2), linked
 *              at the fixed address APP_IMAGE_INFO_ADDR (the slot tail:
 *              0x45FE0 for slot A, 0x7BFE0 for slot B - see the per-slot
 *              linker scripts) through the .imageinfo section. This file
 *              compiles ONCE and links into BOTH slot images: every
 *              patchable field carries its link-time sentinel, and
 *              cmake/scripts/patch_crc.py app --slot a|b rewrites
 *              imageEnd (slot info address), crc32 (whole-slot-image CRC
 *              over [slotBase, slotInfoAddr)), buildTime (git HEAD commit
 *              epoch) and metaCrc (CRC over the block's first 20 bytes)
 *              after the link. The Boot validates all of them before
 *              jumping.
 *
 *              Also hosts the A/B runtime-slot detection for the App
 *              display (App_GetRunningSlot): the Boot writes the activated
 *              slot into the SRAM handshake block (BOOT_CMD_JUMP_TO_APP)
 *              right before the jump; this App consumes it once at
 *              startup, falling back to its own linked info-block address
 *              (which names the slot by construction).
 *-----------------------------------------------------------------------------
 */

#include "AppImageInfo.h"
#include "AppSlots.h"
#include "Boot_Handshake.h"

const AppImageInfoType gAppImageInfo
    __attribute__((section(".imageinfo"), used)) =
{
    APP_IMAGE_MAGIC,           /*magic "APIM"*/
    APP_IMAGE_VERSION,         /*metadata layout version 2 (dual-slot)*/
    APP_IMAGE_END_PATCH_ME,    /*imageEnd - patched per slot post-build*/
    APP_IMAGE_CRC_PATCH_ME,    /*crc32 - patched post-build, never by hand*/
    APP_IMAGE_TIME_PATCH_ME,   /*buildTime - patched post-build: git HEAD epoch*/
    0U,                        /*metaCrc - patched post-build LAST (covers all above)*/
    {0U, 0U}                   /*reserved, left erased*/
};

/*running slot for the OLED runtime line: APP_SLOT_A / APP_SLOT_B, or
APP_SLOT_NONE when neither the handshake nor the link address names one
(cannot happen on a correctly linked image - belt and suspenders).*/
uint8 App_GetRunningSlot(void)
{
    /*1) the handshake record the Boot wrote right before the jump.
    Consumed immediately so a later App-initiated flashing handover
    (Uds.c overwrites the block) can never be misread afterwards*/
    if((BOOT_HANDSHAKE->magic == BOOT_HANDSHAKE_MAGIC) &&
       (BOOT_HANDSHAKE->cmd == BOOT_CMD_JUMP_TO_APP))
    {
        uint8 slot = (uint8)BOOT_HANDSHAKE->param0;
        BOOT_HANDSHAKE->magic = 0UL;
        BOOT_HANDSHAKE->cmd = 0UL;
        BOOT_HANDSHAKE->param0 = 0UL;
        BOOT_HANDSHAKE->param1 = 0UL;
        if(slot < APP_SLOT_COUNT)
        {
            return slot;
        }
    }

    /*2) fallback: this image's own info block IS linked at its slot's
    tail (thin per-slot linker scripts), so its address names the slot
    without any state at all*/
    if((uint32)(uintptr_t)&gAppImageInfo == APP_SLOT_A_INFO_ADDR)
    {
        return APP_SLOT_A;
    }
    if((uint32)(uintptr_t)&gAppImageInfo == APP_SLOT_B_INFO_ADDR)
    {
        return APP_SLOT_B;
    }
    return APP_SLOT_NONE;
}

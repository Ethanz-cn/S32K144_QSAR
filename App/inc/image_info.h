/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: image_info.h
 * Author: Ethan_z
 * CreateDate: 2026-12-16
 * Description: App image metadata / running-slot interface. The metadata
 *              block itself is a pure link artifact (App/src/image_info.c,
 *              contract in Common/AppImageInfo.h) - only the runtime slot
 *              detection is exported.
 *-----------------------------------------------------------------------------
 */

#ifndef IMAGE_INFO_H
#define IMAGE_INFO_H

#include "typedefs.h"
#include "AppSlots.h"   /*APP_SLOT_A/B/NONE constants*/

/*A/B slot this image runs from (App/src/image_info.c): consumes the
BOOT_CMD_JUMP_TO_APP handshake record the Boot wrote before the jump,
falls back to the image's own linked info-block address. Returns
APP_SLOT_A / APP_SLOT_B (Common/AppSlots.h), or APP_SLOT_NONE when neither
names a slot. Call ONCE early (main, before the RTOS starts).*/
uint8 App_GetRunningSlot(void);

/*the consumed slot, defined in App/src/main.c (main() fills it before the
RTOS starts) - the OLED runtime line reads it directly ("RUN:A/B")*/
extern uint8 g_appRunningSlot;

#endif /* IMAGE_INFO_H */

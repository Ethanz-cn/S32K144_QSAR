/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 *-----------------------------------------------------------------------------
 */

#ifndef BOOT_H
#define BOOT_H

#include "api.h"
#include "typedefs.h"

/*TRUE when the slot's App image metadata (Common/AppSlots.h/AppImageInfo.h)
validates AND the whole-image CRC matches the flash content. Parameters:
APP_SLOT_A / APP_SLOT_B (Common/AppSlots.h).*/
boolean Boot_IsAppValid(uint8 slot);

/*Validate the chosen slot image and jump (writes the BOOT_CMD_JUMP_TO_APP
handshake record with the slot index for the App runtime display first).
Returns without jumping when the SP/PC sanity checks refuse the image -
main() then stays in the flashing session.*/
void Boot_JumpToApp(uint8 slot);

#endif

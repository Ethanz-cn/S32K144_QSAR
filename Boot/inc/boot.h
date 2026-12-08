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

/*TRUE when the App image metadata (magic + build-time whole-image CRC,
 * Common/AppImageInfo.h) validates against the flash content*/
boolean Boot_IsAppValid(void);

void Boot_JumpToApp(void);

#endif

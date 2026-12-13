/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot_security.h
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: Boot-side Security Access (27) algorithm, levels 03/04 with a
 *              4-byte seed, arming the flashing-services gate (31/34/36/37
 *              answer NRC 0x33 while locked). The unlock never crosses the
 *              App->Boot reset: ISO 14229 resets the security state per
 *              session, so the Boot re-authenticates with its own levels.
 *
 *              DEMO ALGORITHM: key = rotateLeft7(seed) ^ 0x9E3779B9
 *              (32-bit). Production must use the OEM's algorithm - swap
 *              getSeed/verifyKey in boot_security.c, the generic layer in
 *              Uds.c stays untouched.
 *-----------------------------------------------------------------------------
 */

#ifndef BOOT_SECURITY_H
#define BOOT_SECURITY_H

#include "typedefs.h"

/*register the Boot security config with the Uds module; call at flash-mode
entry, next to Uds_SetFlashingHandlers*/
void BootSec_Init(void);

#endif /* BOOT_SECURITY_H */

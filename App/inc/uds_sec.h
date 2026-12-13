/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: uds_sec.h
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: App-side Security Access (27) algorithm, levels 01/02 with a
 *              2-byte seed. The generic seed/key state machine lives in the
 *              shared Uds module (Uds_SecurityConfigType); only the secret
 *              algorithm is image-owned here. The unlock arms the App's
 *              10 02 programming handover gate (NRC 0x33 while locked).
 *
 *              DEMO ALGORITHM: key = rotateLeft3(seed) ^ 0x5A17 (16-bit).
 *              Fine for development; production must use the OEM's
 *              algorithm (replay-safe, real entropy) - swap getSeed/
 *              verifyKey here, the generic layer stays untouched.
 *-----------------------------------------------------------------------------
 */

#ifndef UDS_SEC_H
#define UDS_SEC_H

#include "typedefs.h"

/*register the App security config with the Uds module; call before the
first UDS request can be answered (5ms task, next to UdsDid_Init)*/
void UdsSec_Init(void);

#endif /* UDS_SEC_H */

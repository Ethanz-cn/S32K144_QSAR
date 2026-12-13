/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: uds_did.h
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: App-owned UDS DID services (22/2E) with external flash
 *              (W25Q64) persistence. The DID table, its RAM cache and the
 *              flash record live HERE; the shared Uds module only forwards
 *              the two services into the handlers registered by
 *              UdsDid_Init (Uds_SetDidHandlers). Long erase/write jobs run
 *              under the NRC 0x78 pending machinery (same pattern as the
 *              Boot's Fl module).
 *-----------------------------------------------------------------------------
 */

#ifndef UDS_DID_H
#define UDS_DID_H

#include "typedefs.h"

/*probe the W25Q64, restore the writable DID values from the flash record
(valid magic + CRC) or keep the compiled-in defaults, and register the
22/2E handlers with the Uds module. Call before Uds_Init, in the task
that also runs UdsDid_MainFunction*/
void UdsDid_Init(void);

/*persist job, call every cycle right after Uds_MainFunction (same task):
saves the writable DID blob to external flash when dirty; the pending 2E
gets its final positive/negative response here*/
void UdsDid_MainFunction(void);

/*service handlers (registered by UdsDid_Init, Uds_ServiceHandlerType
signature) - public for visibility/testability*/
void UdsDid_ProcessRead22(const uint8* request, uint16 length);
void UdsDid_ProcessWrite2E(const uint8* request, uint16 length);

#endif /* UDS_DID_H */

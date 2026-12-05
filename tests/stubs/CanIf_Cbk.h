/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: CanIf_Cbk.h (stub)
 * Description: The real header (MCAL side) declares the callbacks the CAN
 *              driver invokes into CanIf. Manual_CanIf.c defines them and
 *              the tests drive them directly to simulate the CAN interrupt
 *              path, so the stub carries those declarations.
 *-----------------------------------------------------------------------------
 */

#ifndef CANIF_CBK_H_STUB_H
#define CANIF_CBK_H_STUB_H

#include "CanIf_Types.h"

void CanIf_TxConfirmation(PduIdType CanTxPduId);
void CanIf_RxIndication(const Can_HwType* Mailbox, const PduInfoType* PduInfoPtr);
void CanIf_ControllerBusOff(uint8 ControllerId);
void CanIf_ControllerModeIndication(uint8 ControllerId, Can_ControllerStateType ControllerMode);

#endif /* CANIF_CBK_H_STUB_H */

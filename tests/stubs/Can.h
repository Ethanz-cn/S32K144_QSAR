/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: Can.h (stub)
 * Description: Minimal stand-in for the MCAL Can.h surface used by
 *              Manual_CanIf.c/CanTp.c. The real MCAL sources are not in
 *              the repository (copyright), so the host test suite shadows
 *              them with this stub. Adds a frame-capture API so tests can
 *              observe what the stack puts on the bus.
 *-----------------------------------------------------------------------------
 */

#ifndef CAN_H_STUB_H
#define CAN_H_STUB_H

#include "typedefs.h"

typedef uint32 Can_IdType;
typedef uint16 Can_HwHandleType;
typedef uint16 PduLengthType;

typedef struct
{
    Can_IdType      id;
    PduIdType       swPduHandle;
    PduLengthType   length;
    uint8*          sdu;
} Can_PduType;

/*object ids as referenced by Manual_CanIf.c (normally from Can_Cfg.h)*/
#define CanHardwareObject_Tx        ((Can_HwHandleType)0U)
#define CanHardwareObject_Tx_Uds    ((Can_HwHandleType)1U)
#define CanHardwareObject_Tx_1939   ((Can_HwHandleType)2U)

Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType* PduInfoPtr);

/*---- host test support: capture of everything Can_Write transmits ----*/
uint16 CanStub_TxCaptured(void);                /*number of frames captured*/
const uint8* CanStub_TxFrame(uint16 index);     /*full 8-byte frame payload*/
Can_IdType CanStub_TxId(uint16 index);          /*CAN id of frame index*/
void CanStub_TxReset(void);                     /*drop all captured frames*/
void CanStub_TxConfirmPending(void);            /*run the TX-done ISR for every frame on the bus (CanIf -> CanTp -> Uds confirmation chain)*/

#endif /* CAN_H_STUB_H */

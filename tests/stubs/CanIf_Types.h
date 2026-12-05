/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: CanIf_Types.h (stub)
 * Description: Minimal stand-in for the MCAL CanIf types used by
 *              Manual_CanIf.c: the RX indication mailbox and PDU info.
 *-----------------------------------------------------------------------------
 */

#ifndef CANIF_TYPES_H_STUB_H
#define CANIF_TYPES_H_STUB_H

#include "Can.h"

/*the real type carries controller/ref handle info; Manual_CanIf.c only
routes on CanId (standard frames -> UDS queue, extended -> J1939 queue)*/
typedef struct
{
    Can_IdType CanId;
} Can_HwType;

typedef struct
{
    uint8*          SduDataPtr;
    PduLengthType   SduLength;
} PduInfoType;

typedef enum
{
    CAN_CS_STOPPED = 0U,
    CAN_CS_STARTED
} Can_ControllerStateType;

#endif /* CANIF_TYPES_H_STUB_H */

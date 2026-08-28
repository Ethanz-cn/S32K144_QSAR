/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Cal
 * FileName: Manual_CanIf.c
 * Author: Ethan_z
 * CreateDate: 2026-08-12 21:32:43
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "Manual_CanIf.h"
#include "CanTp.h"

#define CANIF_RX_QUEUE_NUM     4U
#define CANIF_RX_DATA_MAX      8U

typedef struct
{
    Can_IdType          canId;
    uint8               data[CANIF_RX_DATA_MAX];
    PduLengthType       len;
} CanIfRxItemType;

static CanIfRxItemType gRxBuf[CANIF_RX_QUEUE_NUM];
static uint8 gWrIdx = 0U; 
static uint8 gRdIdx = 0U; 

void CanIf_RxQueueInit(void)
{
    gWrIdx = 0U;
    gRdIdx = 0U;
    (void)memset(gRxBuf, 0, sizeof(gRxBuf));
}

static inline boolean CanIf_IsQueueFull(void)
{
    uint8 nextWr = gWrIdx + 1U;
    if(nextWr >= CANIF_RX_QUEUE_NUM)
    {
        nextWr = 0U;
    }
    return (nextWr == gRdIdx);
}

/*CanIf callback function implementation, just to avoid compiler errors
in reality this function is already implemented in CanIf layer*/
void CanIf_ControllerBusOff(uint8 ControllerId)
{
    (void)ControllerId;
}

/*CanIf callback function implementation, just to avoid compiler errors
in reality this function is already implemented in CanIf layer*/
void CanIf_ControllerModeIndication(uint8 ControllerId, Can_ControllerStateType ControllerMode )
{
    (void)ControllerId;
    (void)ControllerMode;
}

/*CanIf callback function implementation to set the flag when a message is transmited
this function is called by the CAN interrupt.
In reality this function is already implemented in CanIf layer*/
void CanIf_TxConfirmation( PduIdType CanTxPduId )
{
    if(CanTxPduId == Pdu_Tx_Uds)
    {
        CanTp_TxConfirmation(CAN_TP_TX_PDU_ID);
    }
}

/*CanIf callback function implementation to set the flag when a message is received
this function is called by the CAN interrupt.
In reality this function is already implemented in CanIf layer*/
void CanIf_RxIndication(const Can_HwType* Mailbox, const PduInfoType* PduInfoPtr )
{
    if((NULL_PTR == Mailbox) || (NULL_PTR == PduInfoPtr) || (NULL_PTR == PduInfoPtr->SduDataPtr))
    {
        return;
    }

    if(CanIf_IsQueueFull() == TRUE)
    {
        return;
    }

    CanIfRxItemType* pItem = &gRxBuf[gWrIdx];
    pItem->canId = Mailbox->CanId;
    pItem->len = PduInfoPtr->SduLength;
    (void)memcpy(pItem->data, PduInfoPtr->SduDataPtr, pItem->len);

    gWrIdx ++;
    if(gWrIdx >= CANIF_RX_QUEUE_NUM)
    {
        gWrIdx = 0U;
    }
}

boolean CanIf_GetRxFrame(Can_IdType* canId, uint8* data, PduLengthType* len)
{
    if((canId == NULL_PTR) || (data == NULL_PTR) || (len == NULL_PTR))
    {
        return FALSE;
    }

    if(gWrIdx == gRdIdx)
    {
        return FALSE;
    }

    CanIfRxItemType* pItem = &gRxBuf[gRdIdx];
    *canId = pItem->canId;
    *len = pItem->len;
    (void)memcpy(data, pItem->data, pItem->len);

    gRdIdx ++;
    if(gRdIdx >= CANIF_RX_QUEUE_NUM)
    {
        gRdIdx = 0U;
    }
    return TRUE;
}

Std_ReturnType CanIf_TransmitFrame(Can_IdType canId, const uint8* data, PduLengthType len)
{
    Can_PduType pduInfo;

    if((data == NULL_PTR) || (len > 8U))
    {
        return E_NOT_OK;
    }

    pduInfo.id = canId;
    pduInfo.swPduHandle = Pdu_Tx_Uds;
    pduInfo.length = len;
    pduInfo.sdu = (uint8*)data;

    return Can_Write(CanHardwareObject_Tx_Uds, &pduInfo);
}

void CanIf_Transmit(void)
{
    Can_PduType PduInfo;
    uint8 Can_bytes[8U] = {0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x11U, 0x12U};

    /*Fill the structure with the information to be transmitted*/
    PduInfo.id = 0x123u;
    PduInfo.swPduHandle = Pdu_Tx;
    PduInfo.length = 8u;
    PduInfo.sdu = Can_bytes;

    Can_Write(CanHardwareObject_Tx, &PduInfo);
}
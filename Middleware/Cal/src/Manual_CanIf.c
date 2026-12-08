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

#include <string.h>
#include "Manual_CanIf.h"
#include "CanTp.h"

/*64 entries: the CanTp MainFunction drain runs on the 5ms tick, and a full
speed ISO-TP burst (STmin = 0) delivers ~20 CFs per tick at 500 kbit/s - a
4-deep queue dropped most of a 36 block and broke the block sequence on the
first real board*/
#define CANIF_RX_QUEUE_NUM     64U
#define CANIF_J1939_QUEUE_NUM  8U
#define CANIF_RX_DATA_MAX      8U
/*Can driver reports extended frames with bit31 set (FLEXCAN_MBC_ID_IDE_U32)*/
#define CANIF_EXT_ID_FLAG      0x80000000UL

typedef struct
{
    Can_IdType          canId;
    uint8               data[CANIF_RX_DATA_MAX];
    PduLengthType       len;
} CanIfRxItemType;

static CanIfRxItemType gRxBuf[CANIF_RX_QUEUE_NUM];
static uint8 gWrIdx = 0U;
static uint8 gRdIdx = 0U;

/*Separate queue for J1939 (CAN1), extended frames only*/
static CanIfRxItemType gJ1939RxBuf[CANIF_J1939_QUEUE_NUM];
static uint8 gJ1939WrIdx = 0U;
static uint8 gJ1939RdIdx = 0U;

void CanIf_RxQueueInit(void)
{
    gWrIdx = 0U;
    gRdIdx = 0U;
    (void)memset(gRxBuf, 0, sizeof(gRxBuf));
    gJ1939WrIdx = 0U;
    gJ1939RdIdx = 0U;
    (void)memset(gJ1939RxBuf, 0, sizeof(gJ1939RxBuf));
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

static inline boolean CanIf_IsJ1939QueueFull(void)
{
    uint8 nextWr = gJ1939WrIdx + 1U;
    if(nextWr >= CANIF_J1939_QUEUE_NUM)
    {
        nextWr = 0U;
    }
    return (nextWr == gJ1939RdIdx);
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
    else
    {
        /*Pdu_Tx_1939: Open-SAE-J1939 sends fire and forget, no confirmation needed*/
    }
}

/*CanIf callback function implementation to set the flag when a message is received
this function is called by the CAN interrupt.
In reality this function is already implemented in CanIf layer*/
void CanIf_RxIndication(const Can_HwType* Mailbox, const PduInfoType* PduInfoPtr )
{
    CanIfRxItemType* pItem;
    uint8* pWrIdx;
    uint8 queueNum;

    if((NULL_PTR == Mailbox) || (NULL_PTR == PduInfoPtr) || (NULL_PTR == PduInfoPtr->SduDataPtr))
    {
        return;
    }

    /*Route by frame format: extended (bit31 set) comes from CAN1 -> J1939 queue,
    standard (UDS 0x7e0 from CAN0) -> original queue*/
    if(((uint32)Mailbox->CanId & CANIF_EXT_ID_FLAG) != 0U)
    {
        if(CanIf_IsJ1939QueueFull() == TRUE)
        {
            return;
        }
        pItem = &gJ1939RxBuf[gJ1939WrIdx];
        pWrIdx = &gJ1939WrIdx;
        queueNum = CANIF_J1939_QUEUE_NUM;
    }
    else
    {
        if(CanIf_IsQueueFull() == TRUE)
        {
            return;
        }
        pItem = &gRxBuf[gWrIdx];
        pWrIdx = &gWrIdx;
        queueNum = CANIF_RX_QUEUE_NUM;
    }

    pItem->canId = Mailbox->CanId;
    pItem->len = PduInfoPtr->SduLength;
    (void)memcpy(pItem->data, PduInfoPtr->SduDataPtr, pItem->len);

    (*pWrIdx) ++;
    if(*pWrIdx >= queueNum)
    {
        *pWrIdx = 0U;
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

boolean CanIf_GetJ1939Frame(Can_IdType* canId, uint8* data, PduLengthType* len)
{
    if((canId == NULL_PTR) || (data == NULL_PTR) || (len == NULL_PTR))
    {
        return FALSE;
    }

    if(gJ1939WrIdx == gJ1939RdIdx)
    {
        return FALSE;
    }

    CanIfRxItemType* pItem = &gJ1939RxBuf[gJ1939RdIdx];
    *canId = pItem->canId;
    *len = pItem->len;
    (void)memcpy(data, pItem->data, pItem->len);

    gJ1939RdIdx ++;
    if(gJ1939RdIdx >= CANIF_J1939_QUEUE_NUM)
    {
        gJ1939RdIdx = 0U;
    }
    return TRUE;
}

Std_ReturnType CanIf_TransmitJ1939Frame(Can_IdType canId, const uint8* data, PduLengthType len)
{
    Can_PduType pduInfo;

    if((data == NULL_PTR) || (len > 8U))
    {
        return E_NOT_OK;
    }

    /*Can_Write needs the extended flag in bit31 to set IDE for the MIXED/EXTENDED HTH*/
    pduInfo.id = (Can_IdType)(((uint32)canId & 0x1FFFFFFFUL) | CANIF_EXT_ID_FLAG);
    pduInfo.swPduHandle = Pdu_Tx_1939;
    pduInfo.length = len;
    pduInfo.sdu = (uint8*)data;

    return Can_Write(CanHardwareObject_Tx_1939, &pduInfo);
}
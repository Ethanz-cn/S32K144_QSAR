/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: CanTp.c
 * Author: Ethan_z
 * CreateDate: 2026-08-24 19:56:37
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "CanTp.h"
#include "Manual_CanIf.h"

#define CAN_TP_FRAME_LEN       8U
#define CAN_TP_FF_DATA_LEN     6U
#define CAN_TP_CF_DATA_LEN     7U

static CanTp_StateType gState;
static uint8 gRxData[CAN_TP_MAX_DATA_LEN];
static uint16 gRxLength;
static uint16 gRxIndex;
static uint8 gRxSequence;
static CanTp_RxIndicationCb gRxIndicationCb;
static CanTp_TxConfirmationCb gTxConfirmationCb;

static Std_ReturnType CanTp_SendFrame(const uint8* data)
{
    return CanIf_TransmitFrame(CAN_TP_TX_CAN_ID, data, CAN_TP_FRAME_LEN);
}

static void CanTp_CompleteRx(void)
{
    if(gRxIndicationCb != NULL_PTR)
    {
        gRxIndicationCb(CAN_TP_RX_PDU_ID, gRxData, gRxLength);
    }
    gState = CAN_TP_STATE_IDLE;
}

void CanTp_Init(void)
{
    gRxIndicationCb = NULL_PTR;
    gTxConfirmationCb = NULL_PTR;
    CanTp_Reset();
}

void CanTp_Reset(void)
{
    gState = CAN_TP_STATE_IDLE;
    gRxLength = 0U;
    gRxIndex = 0U;
    gRxSequence = 0U;
    (void)memset(gRxData, 0, sizeof(gRxData));
}

CanTp_StateType CanTp_GetState(void)
{
    return gState;
}

void CanTp_SetTxConfirmationCb(CanTp_TxConfirmationCb cb)
{
    gTxConfirmationCb = cb;
}

void CanTp_SetRxIndicationCb(CanTp_RxIndicationCb cb)
{
    gRxIndicationCb = cb;
}

Std_ReturnType CanTp_Send(PduIdType pduId, const uint8* data, uint16 length)
{
    uint8 frame[CAN_TP_FRAME_LEN] = {0U};
    uint16 offset;
    uint8 sequence;

    if((pduId != CAN_TP_TX_PDU_ID) || (data == NULL_PTR) ||
       (length == 0U) || (length > CAN_TP_MAX_DATA_LEN) ||
       (gState != CAN_TP_STATE_IDLE))
    {
        return E_NOT_OK;
    }

    if(length <= CAN_TP_SF_DL_MAX)
    {
        frame[0U] = (uint8)length;
        (void)memcpy(&frame[1U], data, length);
        gState = CAN_TP_STATE_SENDING_SF;
        if(CanTp_SendFrame(frame) != E_OK)
        {
            gState = CAN_TP_STATE_IDLE;
            return E_NOT_OK;
        }
    }
    else
    {
        frame[0U] = (uint8)(0x10U | ((length >> 8U) & 0x0FU));
        frame[1U] = (uint8)(length & 0xFFU);
        (void)memcpy(&frame[2U], data, CAN_TP_FF_DATA_LEN);
        gState = CAN_TP_STATE_SENDING_FF;
        if(CanTp_SendFrame(frame) != E_OK)
        {
            gState = CAN_TP_STATE_IDLE;
            return E_NOT_OK;
        }

        offset = CAN_TP_FF_DATA_LEN;
        sequence = 1U;
        while(offset < length)
        {
            (void)memset(frame, 0, sizeof(frame));
            frame[0U] = (uint8)(0x20U | (sequence & 0x0FU));
            frame[1U] = 0U;
            gState = CAN_TP_STATE_SENDING_CF;
            {
                uint16 remaining = length - offset;
                uint16 copyLength = (remaining > CAN_TP_CF_DATA_LEN) ? CAN_TP_CF_DATA_LEN : remaining;
                (void)memcpy(&frame[1U], &data[offset], copyLength);
                if(CanTp_SendFrame(frame) != E_OK)
                {
                    gState = CAN_TP_STATE_IDLE;
                    return E_NOT_OK;
                }
                offset += copyLength;
            }
            sequence = (uint8)((sequence + 1U) & 0x0FU);
        }
    }

    gState = CAN_TP_STATE_IDLE;
    if(gTxConfirmationCb != NULL_PTR)
    {
        gTxConfirmationCb(pduId);
    }
    return E_OK;
}

void CanTp_RxIndication(const uint8* data, uint16 length)
{
    uint8 frameType;
    uint16 messageLength;
    uint16 copyLength;

    if((data == NULL_PTR) || (length == 0U) || (length > CAN_TP_FRAME_LEN))
    {
        return;
    }

    frameType = data[0U] & 0xF0U;
    if(frameType == 0x00U)
    {
        messageLength = data[0U] & 0x0FU;
        if((messageLength == 0U) || (messageLength > (length - 1U)))
        {
            return;
        }
        (void)memcpy(gRxData, &data[1U], messageLength);
        gRxLength = messageLength;
        CanTp_CompleteRx();
    }
    else if(frameType == 0x10U)
    {
        messageLength = (uint16)(((uint16)(data[0U] & 0x0FU) << 8U) | data[1U]);
        if((messageLength == 0U) || (messageLength > CAN_TP_MAX_DATA_LEN) ||
           (length < 2U))
        {
            return;
        }
        copyLength = length - 2U;
        if(copyLength > messageLength)
        {
            copyLength = messageLength;
        }
        (void)memcpy(gRxData, &data[2U], copyLength);
        gRxLength = messageLength;
        gRxIndex = copyLength;
        gRxSequence = 1U;
        gState = (gRxIndex == gRxLength) ? CAN_TP_STATE_IDLE : CAN_TP_STATE_RECEIVING_CF;
        if(gState == CAN_TP_STATE_IDLE)
        {
            CanTp_CompleteRx();
        }
    }
    else if((frameType == 0x20U) && (gState == CAN_TP_STATE_RECEIVING_CF))
    {
        if((data[0U] & 0x0FU) != gRxSequence)
        {
            CanTp_Reset();
            return;
        }
        copyLength = length - 1U;
        if(copyLength > (gRxLength - gRxIndex))
        {
            copyLength = gRxLength - gRxIndex;
        }
        (void)memcpy(&gRxData[gRxIndex], &data[1U], copyLength);
        gRxIndex += copyLength;
        gRxSequence = (uint8)((gRxSequence + 1U) & 0x0FU);
        if(gRxIndex >= gRxLength)
        {
            CanTp_CompleteRx();
        }
    }
}

void CanTp_MainFunction(void)
{
    Can_IdType canId;
    uint8 data[CAN_TP_FRAME_LEN];
    PduLengthType length;

    while(CanIf_GetRxFrame(&canId, data, &length) == TRUE)
    {
        if(canId == CAN_TP_RX_CAN_ID)
        {
            CanTp_RxIndication(data, length);
        }
    }
}

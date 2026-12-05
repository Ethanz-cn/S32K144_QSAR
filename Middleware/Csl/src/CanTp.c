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

#include <string.h>
#include "CanTp.h"
#include "Manual_CanIf.h"

#define CAN_TP_FRAME_LEN       8U
#define CAN_TP_FF_DATA_LEN     6U
#define CAN_TP_CF_DATA_LEN     7U
#define CANTP_NUMBER_OF_SUBSTATES  9U
#define CANTP_NUMBER_OF_FRAME_TYPES  4U

static void CanTp_StateIdle(void);
static void CanTp_StateTxTransmissionRequestAccepted(void);
static void CanTp_StateTxWaitForTransmitConfirmation(void);
static void CanTp_StateTxWaitForFlowControlFrame(void);
static void CanTp_StateTxSendConsecutiveFrame(void);
static void CanTp_StateRxReceptionRequestAccepted(void);
static void CanTp_StateRxSendFlowControl(void);
static void CanTp_StateRxWaitForFcTransmitConfirmation(void);
static void CanTp_StateRxWaitForConsecutiveFrame(void);
static void CanTp_CreateSingleFrame(uint8* frame);
static void CanTp_CreateFirstFrame(uint8* frame);
static void CanTp_CreateConsecutiveFrame(uint8* frame);
static void CanTp_CreateFlowControlFrame(uint8* frame);
static void CanTp_ProcessSingleFrame(const uint8* data, uint16 length);
static void CanTp_ProcessFirstFrame(const uint8* data, uint16 length);
static void CanTp_ProcessConsecutiveFrame(const uint8* data, uint16 length);
static void CanTp_ProcessFlowControlFrame(const uint8* data, uint16 length);

typedef enum
{
    CAN_TP_FRAME_SINGLE = 0U,
    CAN_TP_FRAME_FIRST,
    CAN_TP_FRAME_CONSECUTIVE,
    CAN_TP_FRAME_FLOW_CONTROL,
    CAN_TP_FRAME_INVALID
} CanTp_FrameType;

typedef struct
{
    uint8 data[CAN_TP_MAX_DATA_LEN];
    uint16 length;
    uint16 index;
    uint8 sequence;
    uint8 blockSize;
    uint8 blockCount;
} CanTp_RxContextType;

typedef struct
{
    uint8 data[CAN_TP_MAX_DATA_LEN];
    uint16 length;
    uint16 index;
    uint8 sequence;
    uint8 blockSize;
    uint8 blockCount;
    uint8 stMin;
    uint8 waitCount;
    uint16 flowControlTimerMs;
    uint16 separationTimerMs;
    boolean framePending;
    CanTp_FrameType pendingFrameType;
} CanTp_TxContextType;

typedef struct
{
    CanTp_StateType state;
    CanTp_RxContextType rx;
    CanTp_TxContextType tx;
    CanTp_RxIndicationCb rxIndication;
    CanTp_TxConfirmationCb txConfirmation;
} CanTp_ContextType;

static CanTp_ContextType gCanTp;

typedef void (*CanTp_StateFunctionType)(void);
typedef void (*CanTp_ProcessFrameType)(const uint8* data, uint16 length);
typedef void (*CanTp_CreateFrameType)(uint8* frame);

static const CanTp_StateFunctionType CanTp_StateFunctions[CANTP_NUMBER_OF_SUBSTATES] =
{
    CanTp_StateIdle,
    CanTp_StateTxTransmissionRequestAccepted,
    CanTp_StateTxWaitForTransmitConfirmation,
    CanTp_StateTxWaitForFlowControlFrame,
    CanTp_StateTxSendConsecutiveFrame,
    CanTp_StateRxReceptionRequestAccepted,
    CanTp_StateRxSendFlowControl,
    CanTp_StateRxWaitForFcTransmitConfirmation,
    CanTp_StateRxWaitForConsecutiveFrame
};

static const CanTp_ProcessFrameType CanTp_ProcessFrame[CANTP_NUMBER_OF_FRAME_TYPES] =
{
    CanTp_ProcessSingleFrame,
    CanTp_ProcessFirstFrame,
    CanTp_ProcessConsecutiveFrame,
    CanTp_ProcessFlowControlFrame
};

static const CanTp_CreateFrameType CanTp_CreateFrame[CANTP_NUMBER_OF_FRAME_TYPES] =
{
    CanTp_CreateSingleFrame,
    CanTp_CreateFirstFrame,
    CanTp_CreateConsecutiveFrame,
    CanTp_CreateFlowControlFrame
};

static Std_ReturnType CanTp_SendFrame(const uint8* data, CanTp_FrameType frameType)
{
    Std_ReturnType result;

    result = CanIf_TransmitFrame(CAN_TP_TX_CAN_ID, data, CAN_TP_FRAME_LEN);
    if(result == E_OK)
    {
        gCanTp.tx.framePending = TRUE;
        gCanTp.tx.pendingFrameType = frameType;
    }
    return result;
}

static void CanTp_CreateSingleFrame(uint8* frame)
{
    frame[0U] = (uint8)gCanTp.tx.length;
    (void)memcpy(&frame[1U], gCanTp.tx.data, gCanTp.tx.length);
}

static void CanTp_CreateFirstFrame(uint8* frame)
{
    frame[0U] = (uint8)(0x10U | ((gCanTp.tx.length >> 8U) & 0x0FU));
    frame[1U] = (uint8)(gCanTp.tx.length & 0xFFU);
    (void)memcpy(&frame[2U], gCanTp.tx.data, CAN_TP_FF_DATA_LEN);
}

static void CanTp_CreateConsecutiveFrame(uint8* frame)
{
    uint16 remaining = gCanTp.tx.length - gCanTp.tx.index;
    uint16 copyLength = (remaining > CAN_TP_CF_DATA_LEN) ? CAN_TP_CF_DATA_LEN : remaining;

    frame[0U] = (uint8)(0x20U | (gCanTp.tx.sequence & 0x0FU));
    (void)memcpy(&frame[1U], &gCanTp.tx.data[gCanTp.tx.index], copyLength);
}

static void CanTp_CreateFlowControlFrame(uint8* frame)
{
    frame[0U] = 0x30U;
    frame[1U] = CAN_TP_BS;
    frame[2U] = CAN_TP_STMIN;
}

static void CanTp_SendFlowControl(void)
{
    uint8 frame[CAN_TP_FRAME_LEN] = {0U};

    CanTp_CreateFrame[CAN_TP_FRAME_FLOW_CONTROL](frame);
    gCanTp.state = CAN_TP_STATE_RX_SEND_FLOW_CONTROL;
    if(CanTp_SendFrame(frame, CAN_TP_FRAME_FLOW_CONTROL) == E_OK)
    {
        gCanTp.state = CAN_TP_STATE_RX_WAITING_FLOW_CONTROL_CONFIRMATION;
    }
}

static void CanTp_CompleteRx(void)
{
    gCanTp.state = CAN_TP_STATE_IDLE;
    if(gCanTp.rxIndication != NULL_PTR)
    {
        gCanTp.rxIndication(CAN_TP_RX_PDU_ID, gCanTp.rx.data, gCanTp.rx.length);
    }
}

void CanTp_Init(void)
{
    gCanTp.rxIndication = NULL_PTR;
    gCanTp.txConfirmation = NULL_PTR;
    CanTp_Reset();
}

void CanTp_Reset(void)
{
    (void)memset(&gCanTp.rx, 0, sizeof(gCanTp.rx));
    (void)memset(&gCanTp.tx, 0, sizeof(gCanTp.tx));
    gCanTp.state = CAN_TP_STATE_IDLE;
}

void CanTp_AbortTransmission(void)
{
    (void)memset(&gCanTp.tx, 0, sizeof(gCanTp.tx));
    gCanTp.state = CAN_TP_STATE_IDLE;
}

CanTp_StateType CanTp_GetState(void)
{
    return gCanTp.state;
}

void CanTp_SetTxConfirmationCb(CanTp_TxConfirmationCb cb)
{
    gCanTp.txConfirmation = cb;
}

void CanTp_SetRxIndicationCb(CanTp_RxIndicationCb cb)
{
    gCanTp.rxIndication = cb;
}

Std_ReturnType CanTp_Send(PduIdType pduId, const uint8* data, uint16 length)
{
    if((pduId != CAN_TP_TX_PDU_ID) || (data == NULL_PTR) ||
       (length == 0U) || (length > CAN_TP_MAX_DATA_LEN) ||
         (gCanTp.state != CAN_TP_STATE_IDLE))
    {
        return E_NOT_OK;
    }

    if(length <= CAN_TP_SF_DL_MAX)
    {
        (void)memcpy(gCanTp.tx.data, data, length);
        gCanTp.tx.length = length;
        gCanTp.tx.pendingFrameType = CAN_TP_FRAME_SINGLE;
        gCanTp.state = CAN_TP_STATE_TX_REQUEST_ACCEPTED;
        return E_OK;
    }

    (void)memcpy(gCanTp.tx.data, data, length);
    gCanTp.tx.length = length;
    gCanTp.tx.index = CAN_TP_FF_DATA_LEN;
    gCanTp.tx.sequence = 1U;
    gCanTp.tx.blockSize = 0U;
    gCanTp.tx.blockCount = 0U;
    gCanTp.tx.stMin = 0U;
    gCanTp.tx.waitCount = 0U;
    gCanTp.tx.flowControlTimerMs = CAN_TP_FC_TIMEOUT_MS;
    gCanTp.tx.separationTimerMs = 0U;

    gCanTp.tx.pendingFrameType = CAN_TP_FRAME_FIRST;
    gCanTp.state = CAN_TP_STATE_TX_REQUEST_ACCEPTED;
    return E_OK;
}

void CanTp_TxConfirmation(PduIdType pduId)
{
    if((pduId != CAN_TP_TX_PDU_ID) || (gCanTp.tx.framePending == FALSE))
    {
        return;
    }

    gCanTp.tx.framePending = FALSE;
    if(gCanTp.tx.pendingFrameType == CAN_TP_FRAME_FLOW_CONTROL)
    {
        gCanTp.state = CAN_TP_STATE_RX_WAITING_CONSECUTIVE_FRAME;
    } else if(gCanTp.tx.pendingFrameType == CAN_TP_FRAME_SINGLE)
    {
        gCanTp.state = CAN_TP_STATE_IDLE;
        if(gCanTp.txConfirmation != NULL_PTR)
        {
            gCanTp.txConfirmation(pduId);
        }
    }
    else if(gCanTp.tx.pendingFrameType == CAN_TP_FRAME_FIRST)
    {
        gCanTp.tx.flowControlTimerMs = CAN_TP_FC_TIMEOUT_MS;
        gCanTp.state = CAN_TP_STATE_TX_WAITING_FLOW_CONTROL;
    }
    else if(gCanTp.tx.pendingFrameType == CAN_TP_FRAME_CONSECUTIVE)
    {
        if(gCanTp.tx.index >= gCanTp.tx.length)
        {
            gCanTp.state = CAN_TP_STATE_IDLE;
            if(gCanTp.txConfirmation != NULL_PTR)
            {
                gCanTp.txConfirmation(pduId);
            }
        }
        else if((gCanTp.tx.blockSize != 0U) &&
            (gCanTp.tx.blockCount >= gCanTp.tx.blockSize))
        {
            gCanTp.tx.blockCount = 0U;
            gCanTp.tx.flowControlTimerMs = CAN_TP_FC_TIMEOUT_MS;
            gCanTp.state = CAN_TP_STATE_TX_WAITING_FLOW_CONTROL;
        }
    }
}

static void CanTp_ProcessFlowControl(const uint8* data, uint16 length)
{
    uint8 flowStatus;

    if((gCanTp.state != CAN_TP_STATE_TX_WAITING_FLOW_CONTROL) || (length < 3U))
    {
        return;
    }

    flowStatus = data[0U] & 0x0FU;
    if(flowStatus == CAN_TP_FC_STATUS_CTS)
    {
        gCanTp.tx.blockSize = data[1U];
        gCanTp.tx.blockCount = 0U;
        gCanTp.tx.stMin = data[2U];
        gCanTp.tx.waitCount = 0U;
        gCanTp.tx.flowControlTimerMs = 0U;
        gCanTp.tx.separationTimerMs = 0U;
        gCanTp.state = CAN_TP_STATE_TX_SEND_CONSECUTIVE_FRAME;
    }
    else if(flowStatus == CAN_TP_FC_STATUS_WT)
    {
        gCanTp.tx.waitCount++;
        if(gCanTp.tx.waitCount > CAN_TP_FC_WAIT_LIMIT)
        {
            CanTp_Reset();
        }
    }
    else if(flowStatus == CAN_TP_FC_STATUS_OVFL)
    {
        CanTp_Reset();
    }
}

static void CanTp_SendNextConsecutiveFrame(void)
{
    uint8 frame[CAN_TP_FRAME_LEN] = {0U};
    uint16 remaining;
    uint16 copyLength;

    if((gCanTp.state != CAN_TP_STATE_TX_SEND_CONSECUTIVE_FRAME) ||
       (gCanTp.tx.index >= gCanTp.tx.length) ||
       (gCanTp.tx.framePending == TRUE))
    {
        return;
    }

    if(gCanTp.tx.separationTimerMs != 0U)
    {
        if(gCanTp.tx.separationTimerMs > CAN_TP_MAIN_FUNCTION_PERIOD_MS)
        {
            gCanTp.tx.separationTimerMs -= CAN_TP_MAIN_FUNCTION_PERIOD_MS;
        }
        else
        {
            gCanTp.tx.separationTimerMs = 0U;
        }
        return;
    }

    remaining = gCanTp.tx.length - gCanTp.tx.index;
    copyLength = (remaining > CAN_TP_CF_DATA_LEN) ? CAN_TP_CF_DATA_LEN : remaining;
    CanTp_CreateFrame[CAN_TP_FRAME_CONSECUTIVE](frame);

    if(CanTp_SendFrame(frame, CAN_TP_FRAME_CONSECUTIVE) != E_OK)
    {
        CanTp_Reset();
        return;
    }

    gCanTp.tx.index += copyLength;
    gCanTp.tx.sequence = (uint8)((gCanTp.tx.sequence + 1U) & 0x0FU);
    gCanTp.tx.blockCount++;
    if(gCanTp.tx.stMin <= 127U)
    {
        gCanTp.tx.separationTimerMs = gCanTp.tx.stMin;
    }
}

static void CanTp_StateIdle(void)
{
}

static void CanTp_StateTxTransmissionRequestAccepted(void)
{
    uint8 frame[CAN_TP_FRAME_LEN] = {0U};

    CanTp_CreateFrame[gCanTp.tx.pendingFrameType](frame);
    if(CanTp_SendFrame(frame, gCanTp.tx.pendingFrameType) == E_OK)
    {
        gCanTp.state = CAN_TP_STATE_TX_WAITING_CONFIRMATION;
    }
    else
    {
        CanTp_Reset();
    }
}

static void CanTp_StateTxWaitForTransmitConfirmation(void)
{
}

static void CanTp_StateTxWaitForFlowControlFrame(void)
{
    if(gCanTp.tx.flowControlTimerMs > CAN_TP_MAIN_FUNCTION_PERIOD_MS)
    {
        gCanTp.tx.flowControlTimerMs -= CAN_TP_MAIN_FUNCTION_PERIOD_MS;
    }
    else
    {
        CanTp_Reset();
    }
}

static void CanTp_StateTxSendConsecutiveFrame(void)
{
    CanTp_SendNextConsecutiveFrame();
}

static void CanTp_StateRxReceptionRequestAccepted(void)
{
    gCanTp.state = CAN_TP_STATE_RX_SEND_FLOW_CONTROL;
}

static void CanTp_StateRxSendFlowControl(void)
{
    CanTp_SendFlowControl();
}

static void CanTp_StateRxWaitForFcTransmitConfirmation(void)
{
}

static void CanTp_StateRxWaitForConsecutiveFrame(void)
{
}

static void CanTp_ProcessSingleFrame(const uint8* data, uint16 length)
{
    uint16 messageLength = data[0U] & 0x0FU;

    if((messageLength == 0U) || (messageLength > (length - 1U)))
    {
        return;
    }
    (void)memcpy(gCanTp.rx.data, &data[1U], messageLength);
    gCanTp.rx.length = messageLength;
    CanTp_CompleteRx();
}

static void CanTp_ProcessFirstFrame(const uint8* data, uint16 length)
{
    uint16 messageLength;
    uint16 copyLength;

    if(length < 2U)
    {
        return;
    }
    messageLength = (uint16)(((uint16)(data[0U] & 0x0FU) << 8U) | data[1U]);
    if((messageLength == 0U) || (messageLength > CAN_TP_MAX_DATA_LEN))
    {
        return;
    }
    copyLength = length - 2U;
    if(copyLength > messageLength)
    {
        copyLength = messageLength;
    }
    (void)memcpy(gCanTp.rx.data, &data[2U], copyLength);
    gCanTp.rx.length = messageLength;
    gCanTp.rx.index = copyLength;
    gCanTp.rx.sequence = 1U;
    gCanTp.rx.blockSize = 0U;
    gCanTp.rx.blockCount = 0U;
    if(gCanTp.rx.index == gCanTp.rx.length)
    {
        CanTp_CompleteRx();
    }
    else
    {
        gCanTp.state = CAN_TP_STATE_RX_REQUEST_ACCEPTED;
    }
}

static void CanTp_ProcessConsecutiveFrame(const uint8* data, uint16 length)
{
    uint16 copyLength;

    if(gCanTp.state != CAN_TP_STATE_RX_WAITING_CONSECUTIVE_FRAME)
    {
        return;
    }
    if(length < 2U || (data[0U] & 0x0FU) != gCanTp.rx.sequence)
    {
        CanTp_Reset();
        return;
    }
    copyLength = length - 1U;
    if(copyLength > (gCanTp.rx.length - gCanTp.rx.index))
    {
        copyLength = gCanTp.rx.length - gCanTp.rx.index;
    }
    (void)memcpy(&gCanTp.rx.data[gCanTp.rx.index], &data[1U], copyLength);
    gCanTp.rx.index += copyLength;
    gCanTp.rx.blockCount++;
    gCanTp.rx.sequence = (uint8)((gCanTp.rx.sequence + 1U) & 0x0FU);
    if(gCanTp.rx.index >= gCanTp.rx.length)
    {
        CanTp_CompleteRx();
    }
    else if((gCanTp.rx.blockSize != 0U) &&
            (gCanTp.rx.blockCount >= gCanTp.rx.blockSize))
    {
        gCanTp.rx.blockCount = 0U;
        gCanTp.state = CAN_TP_STATE_RX_REQUEST_ACCEPTED;
    }
}

static void CanTp_ProcessFlowControlFrame(const uint8* data, uint16 length)
{
    CanTp_ProcessFlowControl(data, length);
}

void CanTp_RxIndication(const uint8* data, uint16 length)
{
    uint8 frameType;

    if((data == NULL_PTR) || (length == 0U) || (length > CAN_TP_FRAME_LEN))
    {
        return;
    }

    frameType = data[0U] >> 4U;
    if(frameType < CANTP_NUMBER_OF_FRAME_TYPES)
    {
        CanTp_ProcessFrame[frameType](data, length);
    }
}

void CanTp_MainFunction(void)
{
    Can_IdType canId;
    uint8 data[CAN_TP_FRAME_LEN];
    PduLengthType length;

    while(CanIf_GetRxFrame(&canId, data, &length) == TRUE)
    {
        if((canId == CAN_TP_RX_CAN_ID) ||
           ((canId == CAN_TP_TX_CAN_ID) &&
            (gCanTp.state == CAN_TP_STATE_RX_WAITING_CONSECUTIVE_FRAME)))
        {
            CanTp_RxIndication(data, length);
        }
    }

    if(gCanTp.state < CANTP_NUMBER_OF_SUBSTATES)
    {
        CanTp_StateFunctions[gCanTp.state]();
    }
}

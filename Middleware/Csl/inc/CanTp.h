/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: CanTp.h
 * Author: Ethan_z
 * CreateDate: 2026-08-24 19:57:16
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef CAN_TP_H
#define CAN_TP_H

#include "typedefs.h"

/* CanTP PDU Types */
#define CAN_TP_PCI_TYPE_MASK    0xC0U
#define CAN_TP_PCI_TYPE_FT      0x00U  /* First Frame */
#define CAN_TP_PCI_TYPE_CF      0x20U  /* Consecutive Frame */
#define CAN_TP_PCI_TYPE_BF      0x40U  /* Back Frame (not used in this simple impl) */
#define CAN_TP_PCI_TYPE_FC      0x60U  /* Flow Control */

/* Flow Control Status */
#define CAN_TP_FC_STATUS_CTS    0x00U  /* Clear to Send */
#define CAN_TP_FC_STATUS_WT     0x01U  /* Wait */
#define CAN_TP_FC_STATUS_OVFL   0x02U  /* Overflow */

/* CanTP Configuration */
#define CAN_TP_MAX_DATA_LEN     4095U  /* Maximum transport data length */
/*buffer allocation is asymmetric: the RX side must hold the largest
request (0x36 flashing blocks), the TX side only ever carries small
responses (largest: 62 <did> + data, 20 bytes for the VIN) - keeping TX
small frees ~4KB of SRAM_U in the Boot image. The downloadable RAM flash
driver lives in SRAM_L (Common/FlashDriverInfo.h tracks that area)*/
#define CAN_TP_RX_DATA_LEN      CAN_TP_MAX_DATA_LEN
#define CAN_TP_TX_DATA_LEN      64U
#define CAN_TP_SF_DL_MAX        7U     /* Single Frame data length max */
#define CAN_TP_BS                 0U   /* Unlimited CFs after one FC */
#define CAN_TP_STMIN            0x00U  /* Minimum separation time */
#define CAN_TP_FC_WAIT_LIMIT      3U   /* Maximum FC/WT frames accepted */
#define CAN_TP_MAIN_FUNCTION_PERIOD_MS  5U
#define CAN_TP_FC_TIMEOUT_MS         1000U

/* CanTP PDU IDs (configured for UDS) */
#define CAN_TP_TX_PDU_ID        0U     /* TX PDU ID index */
#define CAN_TP_RX_PDU_ID        0U     /* RX PDU ID index */
#define CAN_TP_RX_CAN_ID        0x7E0U /* Tester to ECU */
#define CAN_TP_TX_CAN_ID        0x7E8U /* ECU to tester */

/* CanTP State */
typedef enum
{
    CAN_TP_STATE_IDLE = 0U,
    CAN_TP_STATE_TX_REQUEST_ACCEPTED,
    CAN_TP_STATE_TX_WAITING_CONFIRMATION,
    CAN_TP_STATE_TX_WAITING_FLOW_CONTROL,
    CAN_TP_STATE_TX_SEND_CONSECUTIVE_FRAME,
    CAN_TP_STATE_RX_REQUEST_ACCEPTED,
    CAN_TP_STATE_RX_SEND_FLOW_CONTROL,
    CAN_TP_STATE_RX_WAITING_FLOW_CONTROL_CONFIRMATION,
    CAN_TP_STATE_RX_WAITING_CONSECUTIVE_FRAME,
} CanTp_StateType;

/* CanTP Callbacks */
typedef void (*CanTp_TxConfirmationCb)(PduIdType PduId);
typedef void (*CanTp_RxIndicationCb)(PduIdType PduId, const uint8* data, uint16 length);

/* Initialization */
void CanTp_Init(void);

/* Main function - call periodically */
void CanTp_MainFunction(void);

/* Send data via CanTP */
Std_ReturnType CanTp_Send(PduIdType PduId, const uint8* data, uint16 length);

/* Receive indication callback (from lower layer) */
void CanTp_RxIndication(const uint8* data, uint16 length);

/* Transmit confirmation callback from CanIf/CAN interrupt. */
void CanTp_TxConfirmation(PduIdType pduId);

/* Abort the current TX transaction before accepting a new diagnostic request. */
void CanTp_AbortTransmission(void);

/* Set callbacks */
void CanTp_SetTxConfirmationCb(CanTp_TxConfirmationCb cb);
void CanTp_SetRxIndicationCb(CanTp_RxIndicationCb cb);

/* Get current state */
CanTp_StateType CanTp_GetState(void);

/* Reset CanTP state machine */
void CanTp_Reset(void);

#endif /* CAN_TP_H */

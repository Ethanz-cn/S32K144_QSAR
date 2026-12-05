/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Cal
 * FileName: Manual_CanIf.h
 * Author: Ethan_z
 * CreateDate: 2026-08-16 16:52:06
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef MANUAL_CANIF_H
#define MANUAL_CANIF_H

#include "typedefs.h"
#include "Mcu.h"
#include "Can.h"
#include "CanIf_Cbk.h"
#include "CanIf_Types.h"

#define Pdu_Tx      0x100
#define Pdu_Tx_Uds  0x101
#define Pdu_Tx_1939 0x102

void CanIf_RxQueueInit(void);
boolean CanIf_GetRxFrame(Can_IdType* canId, uint8* data, PduLengthType* len);
Std_ReturnType CanIf_TransmitFrame(Can_IdType canId, const uint8* data, PduLengthType len);
void CanIf_Transmit(void);
/*J1939 runs on CAN1, only 29bit extended frames are routed to this queue*/
boolean CanIf_GetJ1939Frame(Can_IdType* canId, uint8* data, PduLengthType* len);
Std_ReturnType CanIf_TransmitJ1939Frame(Can_IdType canId, const uint8* data, PduLengthType len);


#endif

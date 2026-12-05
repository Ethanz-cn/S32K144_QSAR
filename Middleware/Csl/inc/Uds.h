/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: Uds.h
 * Author: Ethan_z
 * CreateDate: 2026-08-24 19:59:58
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef UDS_H
#define UDS_H

#include "typedefs.h"

#define UDS_SERVICE_DIAGNOSTIC_SESSION_CONTROL       0x10U
#define UDS_SERVICE_ECU_RESET                        0x11U
#define UDS_SERVICE_READ_DATA_BY_IDENTIFIER          0x22U
#define UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER         0x2EU
#define UDS_DID_VIN                                  0xF190U
#define UDS_DID_HARDWARE_VERSION                     0xF183U
#define UDS_DID_ECU_VERSION                          0xF180U
#define UDS_DID_CALIBRATION_DATA                     0xF182U

#define UDS_SESSION_DEFAULT                          0x01U
#define UDS_SESSION_PROGRAMMING                      0x02U
#define UDS_SESSION_EXTENDED                         0x03U

#define UDS_P2_SERVER_MAX_MS                         50U
#define UDS_P2_STAR_SERVER_MAX_10MS                  500U
#define UDS_P3_SERVER_TIMEOUT_MS                     5000U
#define UDS_S3_SERVER_TIMEOUT_MS                     UDS_P3_SERVER_TIMEOUT_MS
#define UDS_MAIN_FUNCTION_PERIOD_MS                  5U

#define UDS_NEG_RESPONSE_SERVICE_NOT_SUPPORTED       0x11U
#define UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED  0x12U
#define UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH    0x13U
#define UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR      0x24U
#define UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE        0x31U
#define UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE 0x72U

void Uds_Init(void);
void Uds_MainFunction(void);
void Uds_RxIndication(PduIdType pduId, const uint8* data, uint16 length);
uint8 Uds_GetSession(void);

/* Service lifecycle hooks, equivalent to Dcm_SendRsp/Dcm_ServiceFinish. */
void Uds_SendRsp(const uint8* data, uint16 length);
void Uds_ServiceFinish(void);

#endif /* UDS_H */

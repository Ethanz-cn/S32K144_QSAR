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

/*The Uds module is compiled once (Middleware_lib) and linked into both
images, so the App/Boot distinction is a runtime parameter, not an #ifdef.
App: default/programming/extended sessions (10 02 hands over to Boot).
Boot: default/programming sessions only (owns the flashing services).*/
typedef enum
{
    UDS_ROLE_APP = 0U,
    UDS_ROLE_BOOT = 1U
} Uds_RoleType;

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

/*role decides the supported session set; initialSession is clamped to it
(non-default sessions arm the P3 timer, see Uds_P3sTimerCheck)*/
void Uds_Init(Uds_RoleType role, uint8 initialSession);
void Uds_MainFunction(void);
void Uds_RxIndication(PduIdType pduId, const uint8* data, uint16 length);
uint8 Uds_GetSession(void);

/*Boot only: emits the 50 xx positive response for a session the App handed
over across the reset (the App answers 10 02 with a reset, no response -
this image owns the response, see Boot_Handshake.h). Ignored in App role.*/
void Uds_AnnounceSession(uint8 session);

/* Service lifecycle hooks, equivalent to Dcm_SendRsp/Dcm_ServiceFinish. */
void Uds_SendRsp(const uint8* data, uint16 length);
void Uds_ServiceFinish(void);

#endif /* UDS_H */

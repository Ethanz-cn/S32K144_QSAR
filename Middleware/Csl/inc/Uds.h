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

/*request handler signature shared by the service table and the registered
flashing handlers (Uds_SetFlashingHandlers)*/
typedef void (*Uds_ServiceHandlerType)(const uint8* request, uint16 length);

#define UDS_SUBFUNCTION_MASK                         0x7FU

#define UDS_SERVICE_DIAGNOSTIC_SESSION_CONTROL       0x10U
#define UDS_SERVICE_ECU_RESET                        0x11U
#define UDS_SERVICE_READ_DATA_BY_IDENTIFIER          0x22U
#define UDS_SERVICE_SECURITY_ACCESS                  0x27U
#define UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER         0x2EU
#define UDS_SERVICE_ROUTINE_CONTROL                  0x31U
#define UDS_SERVICE_REQUEST_DOWNLOAD                 0x34U
#define UDS_SERVICE_TRANSFER_DATA                    0x36U
#define UDS_SERVICE_REQUEST_TRANSFER_EXIT            0x37U

/*Reprogramming routine identifiers: 0xFF00/0xFF01 are the ISO 14229-1
predefined ones (0x0202 checkMemory is the de-facto industry standard for
the checksum step); 0xFF02 is this project's RAM flash driver start
(Common/FlashDriverInfo.h); 0xFF03 is this project's A/B slot status read
(Boot/src/Fl.c, response layout in Fl.h - no flash driver needed).*/
#define UDS_ROUTINE_ERASE_MEMORY                     0xFF00U
#define UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES   0xFF01U
#define UDS_ROUTINE_START_FLASH_DRIVER               0xFF02U
#define UDS_ROUTINE_READ_SLOT_STATUS                 0xFF03U
#define UDS_ROUTINE_CHECK_MEMORY                     0x0202U
#define UDS_ROUTINE_SUB_FUNCTION_START               0x01U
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
#define UDS_PENDING_REPEAT_PERIOD_MS                 1000U

#define UDS_NEG_RESPONSE_SERVICE_NOT_SUPPORTED       0x11U
#define UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED  0x12U
#define UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH    0x13U
#define UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR      0x24U
#define UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE        0x31U
#define UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT      0x22U
#define UDS_NEG_RESPONSE_SECURITY_ACCESS_DENIED      0x33U
#define UDS_NEG_RESPONSE_INVALID_KEY                 0x35U
#define UDS_NEG_RESPONSE_EXCESS_NUMBER_OF_ATTEMPTS   0x36U
#define UDS_NEG_RESPONSE_REQUIRED_TIME_DELAY_NOT_EXPIRED 0x37U
#define UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE 0x72U
#define UDS_NEG_RESPONSE_UPLOAD_DOWNLOAD_NOT_ACCEPTED 0x70U
#define UDS_NEG_RESPONSE_TRANSFER_DATA_SUSPENDED     0x71U
#define UDS_NEG_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER 0x73U
#define UDS_NEG_RESPONSE_RESPONSE_PENDING            0x78U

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

/*negative response helper (7F <serviceId> <nrc>) - public so the
registered flashing handlers can reject requests the same way the
built-in services do*/
void Uds_SendNegative(uint8 serviceId, uint8 responseCode);

/*Long-job support (responsePending pattern, NRC 0x78 style):
Uds_PendingStart answers 7F <currentSid> 78 and freezes the P2s/P3
timers; the job owner (Fl) completes the service later via
Uds_SendPendingFinal (positive or negative, both allowed). The 78 is
re-sent once per second until the final goes out. A new request while
pending cancels the job through the callback registered with
Uds_SetPendingCancelCb (Fl registers its own at session init).*/
void Uds_PendingStart(void);
void Uds_SendPendingFinal(const uint8* data, uint16 length);
boolean Uds_PendingIsActive(void);
void Uds_SetPendingCancelCb(void (*cancelCb)(void));

/*Flashing service handlers (31/34/36/37), owned by the Boot's flash
download module (Boot/src/Fl.c): the Boot registers them at flash-mode
entry. Until registered - or in the App image, which never sits in the
programming session - the four services answer 7F <sid> 11.*/
void Uds_SetFlashingHandlers(const Uds_ServiceHandlerType handlers[4U]);

/*DID service handlers (22/2E), owned by the App's DID module (App/src/
uds_did.c): the App registers them at startup together with the external-
flash backing store. Until registered - in the Boot image, which has no
external flash - the two services answer 7F <sid> 11.*/
void Uds_SetDidHandlers(const Uds_ServiceHandlerType handlers[2U]);

/*Security Access (27): the seed/key state machine (seed request -> key
check, attempt counter, delay penalty, per-session lock) lives in the
generic layer; only the SECRET ALGORITHM is image-owned, registered here.
The App arms levels 01/02 (2-byte seed) at startup, the Boot arms 03/04
(4-byte seed) at flash-mode entry - the unlock never crosses the reset
between the images, ISO 14229 resets the security state per session.
Gates: App 10 02 handover and the Boot flashing services (31/34/36/37)
answer NRC 0x33 while locked; NULL_PTR resets to unconfigured (27 -> 0x11).*/
#define UDS_SEC_MAX_FAIL_ATTEMPTS                    3U
#define UDS_SEC_DELAY_MS                             10000U
#define UDS_SEC_MAX_SEED_LEN                         4U

typedef struct
{
    uint8 requestSeedLevel;  /*odd sub-function, e.g. 0x01*/
    uint8 sendKeyLevel;      /*even sub-function, e.g. 0x02*/
    uint8 seedLength;        /*bytes (<= UDS_SEC_MAX_SEED_LEN); the key has
                               the same length and travels big-endian*/
    void (*getSeed)(uint8* seed, uint8 len);   /*fresh non-zero seed*/
    boolean (*verifyKey)(const uint8* seed, const uint8* key, uint8 len);
} Uds_SecurityConfigType;

void Uds_SetSecurityConfig(const Uds_SecurityConfigType* config);
boolean Uds_IsSecurityUnlocked(void);

#endif /* UDS_H */

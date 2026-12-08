/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: Uds.c
 * Author: Ethan_z
 * CreateDate: 2026-08-24 19:59:27
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include <string.h>
#include "Uds.h"
#include "Boot_Handshake.h"
#include "CanTp.h"
#include "Mcu.h"

#define UDS_SERVICE_TABLE_SIZE 8U
#define UDS_DID_TABLE_SIZE     4U
#define UDS_DID_RESPONSE_MAX_LENGTH  64U
#define UDS_SUPPRESS_RESPONSE  0x80U

typedef void (*Uds_ServiceHandlerType)(const uint8* request, uint16 length);
typedef void (*Uds_PendingHandlerType)(void);

typedef struct
{
    uint8 serviceId;
    boolean functionalAddressingSupported;
    uint8 sessionSupport[3U];
    Uds_ServiceHandlerType serviceHandler;
    Uds_PendingHandlerType pendingHandler;
} Uds_ServiceTableType;

static Uds_RoleType gRole = UDS_ROLE_APP;
static uint8 gSession = UDS_SESSION_DEFAULT;
static uint32 gP2sTimerMs;
static uint32 gP3sTimerMs;
static uint8 gCurrentService;
static boolean gNewRequest;
static boolean gResponseFinished;
/*responsePending (0x78) machinery, armed by the Fl long jobs (erase,
write, checksum, dependency): the 78 goes out now and repeats once per
second until the final response is sent via Uds_SendPendingFinal*/
static boolean gPendingActive;
static uint8 gPendingService;
static uint16 gPendingRepeatTimerMs;
static void (*gPendingCancelCb)(void);
/*set by ECUReset (0x11) after the positive response is queued; the reset
itself fires in Uds_TxConfirmation so the response leaves the bus first*/
static boolean gEcuResetPending;
static boolean Uds_IsSessionSupportedInRole(uint8 session);
static boolean Uds_IsSessionTransitionAllowed(uint8 requestedSession);
static void Uds_RequestBootFlashing(uint8 subFunctionByte);
static void Uds_TxConfirmation(PduIdType pduId);
static void Uds_ProcessService31(const uint8* request, uint16 length);
static void Uds_ProcessService34(const uint8* request, uint16 length);
static void Uds_ProcessService36(const uint8* request, uint16 length);
static void Uds_ProcessService37(const uint8* request, uint16 length);
static void Uds_PendingCancel(void);
static void Uds_PendingRepeatCheck(void);

static const uint8 gVinData[17U] =
{
    'S', '3', '2', 'K', '1', '4', '4', '-', 'Q', 'S', 'A', 'R', '-', '0', '0', '0', '1'
};

static const uint8 gHwData[4U] =
{
    'H', 'W', '0', '1'
};

typedef struct
{
    uint16 did;
    uint16 dataLength;
    const uint8* readData;
    uint8* writeData;
} Uds_DidTableType;

static uint8 gEcuVersion[4U] = {'1', '.', '0', '0'};
static uint8 gCalibrationData[16U] =
{
    0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU, 0x0FU
};

static const Uds_DidTableType gDidTable[UDS_DID_TABLE_SIZE] =
{
    {UDS_DID_VIN, sizeof(gVinData), gVinData, NULL_PTR},
    {UDS_DID_HARDWARE_VERSION, sizeof(gHwData), gHwData, NULL_PTR},
    {UDS_DID_ECU_VERSION, sizeof(gEcuVersion), gEcuVersion, gEcuVersion},
    {UDS_DID_CALIBRATION_DATA, sizeof(gCalibrationData), gCalibrationData, gCalibrationData}
};

static uint8 gUdsDidResponse[UDS_DID_RESPONSE_MAX_LENGTH];

void Uds_SendNegative(uint8 serviceId, uint8 responseCode)
{
    uint8 response[3U] = {0x7FU, serviceId, responseCode};
    Uds_SendRsp(response, 3U);
}

static const Uds_DidTableType* Uds_FindDid(uint16 did)
{
    uint8 index;

    for(index = 0U; index < UDS_DID_TABLE_SIZE; index++)
    {
        if(gDidTable[index].did == did)
        {
            return &gDidTable[index];
        }
    }

    return NULL_PTR;
}

static void Uds_StartP2sTimer(void)
{
    gP2sTimerMs = UDS_P2_SERVER_MAX_MS;
}

static void Uds_StopP2sTimer(void)
{
    gP2sTimerMs = 0U;
}

static void Uds_StartP3sTimer(void)
{
    if(gSession != UDS_SESSION_DEFAULT)
    {
        gP3sTimerMs = UDS_P3_SERVER_TIMEOUT_MS;
    }
    else
    {
        gP3sTimerMs = 0U;
    }
}

static void Uds_StopP3sTimer(void)
{
    gP3sTimerMs = 0U;
}

static void Uds_P2sTimerCheck(void)
{
    if(gP2sTimerMs > UDS_MAIN_FUNCTION_PERIOD_MS)
    {
        gP2sTimerMs -= UDS_MAIN_FUNCTION_PERIOD_MS;
    }
    else if(gP2sTimerMs != 0U)
    {
        Uds_StopP2sTimer();
        if(gResponseFinished == FALSE)
        {
            Uds_ServiceFinish();
        }
    }
}

static void Uds_P3sTimerCheck(void)
{
    if(gPendingActive == TRUE)
    {
        /*long job running - the session must not drop mid-download,
        Uds_ServiceFinish (final TxConfirmation) restarts the timer*/
        return;
    }

    if(gP3sTimerMs > UDS_MAIN_FUNCTION_PERIOD_MS)
    {
        gP3sTimerMs -= UDS_MAIN_FUNCTION_PERIOD_MS;
    }
    else if(gP3sTimerMs != 0U)
    {
        Uds_StopP3sTimer();
        gSession = UDS_SESSION_DEFAULT;
    }
}

static void Uds_SendSessionResponse(uint8 session)
{
    uint8 response[6U] =
    {
        0x50U,
        session,
        (uint8)(UDS_P2_SERVER_MAX_MS >> 8U),
        (uint8)(UDS_P2_SERVER_MAX_MS & 0xFFU),
        (uint8)(UDS_P2_STAR_SERVER_MAX_10MS >> 8U),
        (uint8)(UDS_P2_STAR_SERVER_MAX_10MS & 0xFFU)
    };
    Uds_SendRsp(response, 6U);
}

static void Uds_ProcessService10(const uint8* request, uint16 length)
{
    uint8 subFunction;

    if(length != 2U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    subFunction = request[1U] & UDS_SUBFUNCTION_MASK;
    if(Uds_IsSessionSupportedInRole(subFunction) == FALSE)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED);
        return;
    }

    if(Uds_IsSessionTransitionAllowed(subFunction) == FALSE)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR);
        return;
    }

    /*App role: 10 02 never switches the session here - the App hands the
    flashing session over to Boot across the reset. No response is sent:
    Boot owns the 50 02 after restart (see Uds_AnnounceSession)*/
    if((gRole == UDS_ROLE_APP) && (subFunction == UDS_SESSION_PROGRAMMING))
    {
        Uds_ServiceFinish();
        Uds_RequestBootFlashing(request[1U]);
        return;
    }

    gSession = subFunction;
    if((request[1U] & UDS_SUPPRESS_RESPONSE) == 0U)
    {
        Uds_SendSessionResponse(subFunction);
    }
    else
    {
        Uds_ServiceFinish();
    }
}

static void Uds_ProcessService22(const uint8* request, uint16 length)
{
    uint16 did;
    const Uds_DidTableType* didEntry;

    if(length != 3U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    did = (uint16)(((uint16)request[1U] << 8U) | request[2U]);
    didEntry = Uds_FindDid(did);

    if((didEntry == NULL_PTR) || (didEntry->readData == NULL_PTR))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
        return;
    }

    gUdsDidResponse[0U] = UDS_SERVICE_READ_DATA_BY_IDENTIFIER + 0x40U;
    gUdsDidResponse[1U] = request[1U];
    gUdsDidResponse[2U] = request[2U];
    if((didEntry->dataLength + 3U) > UDS_DID_RESPONSE_MAX_LENGTH)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
        return;
    }
    (void)memcpy(&gUdsDidResponse[3U], didEntry->readData, didEntry->dataLength);
    Uds_SendRsp(gUdsDidResponse, (uint16)(didEntry->dataLength + 3U));
}

static void Uds_ProcessService2E(const uint8* request, uint16 length)
{
    uint16 did;
    uint16 dataLength;
    const Uds_DidTableType* didEntry;

    if(length < 4U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    did = (uint16)(((uint16)request[1U] << 8U) | request[2U]);
    dataLength = length - 3U;
    didEntry = Uds_FindDid(did);

    if((didEntry == NULL_PTR) || (didEntry->writeData == NULL_PTR) ||
       (dataLength != didEntry->dataLength))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
        return;
    }

    (void)memcpy(didEntry->writeData, &request[3U], dataLength);
    gUdsDidResponse[0U] = UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER + 0x40U;
    gUdsDidResponse[1U] = request[1U];
    gUdsDidResponse[2U] = request[2U];
    Uds_SendRsp(gUdsDidResponse, 3U);
}

/*ECUReset (0x11): sub 0x01 hard / 0x02 keyOffOn / 0x03 soft reset. All
three behave the same here: positive response (0x51 + resetType), then a
hardware reset once the response has left the bus (see Uds_TxConfirmation)
- the App role comes back to boot via the normal jump; the Boot role comes
back to itself/App depending on the flashing session result*/
static void Uds_ProcessService11(const uint8* request, uint16 length)
{
    uint8 subFunction;
    uint8 response[2U];

    if(length != 2U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    subFunction = request[1U] & UDS_SUBFUNCTION_MASK;
    if((subFunction < 0x01U) || (subFunction > 0x03U))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED);
        return;
    }

    if((request[1U] & UDS_SUPPRESS_RESPONSE) == 0U)
    {
        /*positive response queued first; the reset fires in
        Uds_TxConfirmation once the response has left the bus*/
        gEcuResetPending = TRUE;
        response[0U] = UDS_SERVICE_ECU_RESET + 0x40U;
        response[1U] = subFunction;
        Uds_SendRsp(response, 2U);
    }
    else
    {
        /*suppress bit set: no response to wait for, reset immediately*/
        Uds_ServiceFinish();
        Mcu_PerformReset();
    }
}


/*the four flashing services (31/34/36/37) are owned by the Boot flash
download module (Boot/src/Fl.c): the Boot registers their request
handlers at flash-mode entry (Uds_SetFlashingHandlers). The generic
layer stays free of flash-download knowledge, so the App image carries
none of the download state machine.
The suppress bit is deliberately not honored on the flashing services -
the tester sequencing depends on the answers.*/
static Uds_ServiceHandlerType gFlashingHandlers[4U]; /*31, 34, 36, 37*/

static void Uds_ProcessFlashing(uint8 slot, const uint8* request, uint16 length)
{
    if(gFlashingHandlers[slot] != NULL_PTR)
    {
        gFlashingHandlers[slot](request, length);
    }
    else
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_SERVICE_NOT_SUPPORTED);
    }
}

static void Uds_ProcessService31(const uint8* request, uint16 length)
{
    Uds_ProcessFlashing(0U, request, length);
}

static void Uds_ProcessService34(const uint8* request, uint16 length)
{
    Uds_ProcessFlashing(1U, request, length);
}

static void Uds_ProcessService36(const uint8* request, uint16 length)
{
    Uds_ProcessFlashing(2U, request, length);
}

static void Uds_ProcessService37(const uint8* request, uint16 length)
{
    Uds_ProcessFlashing(3U, request, length);
}

void Uds_SetFlashingHandlers(const Uds_ServiceHandlerType handlers[4U])
{
    uint8 i;
    for(i = 0U; i < 4U; i++)
    {
        gFlashingHandlers[i] = handlers[i];
    }
}


static const Uds_ServiceTableType gServiceTable[UDS_SERVICE_TABLE_SIZE] =
{
    {
        UDS_SERVICE_DIAGNOSTIC_SESSION_CONTROL,
        TRUE,
        {UDS_SESSION_DEFAULT, UDS_SESSION_PROGRAMMING, UDS_SESSION_EXTENDED},
        Uds_ProcessService10,
        NULL_PTR
    },
    {
        UDS_SERVICE_READ_DATA_BY_IDENTIFIER,
        TRUE,
        {UDS_SESSION_DEFAULT, UDS_SESSION_PROGRAMMING, UDS_SESSION_EXTENDED},
        Uds_ProcessService22,
        NULL_PTR
    },
    {
        UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER,
        TRUE,
        {UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING, UDS_SESSION_EXTENDED},
        Uds_ProcessService2E,
        NULL_PTR
    },
    {
        UDS_SERVICE_ECU_RESET,
        TRUE,
        {UDS_SESSION_DEFAULT, UDS_SESSION_PROGRAMMING, UDS_SESSION_EXTENDED},
        Uds_ProcessService11,
        NULL_PTR
    },
    {
        UDS_SERVICE_ROUTINE_CONTROL,
        FALSE,
        {UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING},
        Uds_ProcessService31,
        NULL_PTR
    },
    {
        UDS_SERVICE_REQUEST_DOWNLOAD,
        FALSE,
        {UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING},
        Uds_ProcessService34,
        NULL_PTR
    },
    {
        UDS_SERVICE_TRANSFER_DATA,
        FALSE,
        {UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING},
        Uds_ProcessService36,
        NULL_PTR
    },
    {
        UDS_SERVICE_REQUEST_TRANSFER_EXIT,
        FALSE,
        {UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING, UDS_SESSION_PROGRAMMING},
        Uds_ProcessService37,
        NULL_PTR
    }
};

static const Uds_ServiceTableType* Uds_FindService(uint8 serviceId)
{
    uint8 index;

    for(index = 0U; index < UDS_SERVICE_TABLE_SIZE; index++)
    {
        if(gServiceTable[index].serviceId == serviceId)
        {
            return &gServiceTable[index];
        }
    }
    return NULL_PTR;
}

static boolean Uds_IsSessionSupported(const Uds_ServiceTableType* service)
{
    uint8 index;

    for(index = 0U; index < 3U; index++)
    {
        if(service->sessionSupport[index] == gSession)
        {
            return TRUE;
        }
    }

    return FALSE;
}

static boolean Uds_IsSessionSupportedInRole(uint8 session)
{
    if((session == UDS_SESSION_DEFAULT) ||
       (session == UDS_SESSION_PROGRAMMING))
    {
        return TRUE;
    }

    /*extended session exists in the App image only*/
    if((session == UDS_SESSION_EXTENDED) && (gRole == UDS_ROLE_APP))
    {
        return TRUE;
    }

    return FALSE;
}

static boolean Uds_IsSessionTransitionAllowed(uint8 requestedSession)
{
    if(requestedSession == gSession)
    {
        return TRUE;
    }

    if(gRole == UDS_ROLE_APP)
    {
        /*App discipline: 10 03 first, then 10 02 - the jump to Boot only
        happens out of the extended session, so default->programming alone
        stays a sequence error*/
        if((gSession == UDS_SESSION_DEFAULT) &&
           (requestedSession == UDS_SESSION_EXTENDED))
        {
            return TRUE;
        }

        if((gSession == UDS_SESSION_EXTENDED) &&
           (requestedSession == UDS_SESSION_PROGRAMMING))
        {
            return TRUE;
        }
    }
    else
    {
        /*Boot has no extended session: default <-> programming directly*/
        if((gSession == UDS_SESSION_DEFAULT) &&
           (requestedSession == UDS_SESSION_PROGRAMMING))
        {
            return TRUE;
        }

        if((gSession == UDS_SESSION_PROGRAMMING) &&
           (requestedSession == UDS_SESSION_DEFAULT))
        {
            return TRUE;
        }
    }

    return FALSE;
}

/*App role, 10 02 accepted: record the flashing handover in the noinit
handshake block (see Boot_Handshake.h) and reset. param0 carries the raw
subfunction byte: Boot restores the session from the low 7 bits and reads
the suppress bit from bit7 to know whether the 50 02 is expected at all.
The App sends no response - it resets long before the P2 timer would run
out, the positive response comes from Boot via Uds_AnnounceSession()*/
static void Uds_RequestBootFlashing(uint8 subFunctionByte)
{
    BOOT_HANDSHAKE->magic = BOOT_HANDSHAKE_MAGIC;
    BOOT_HANDSHAKE->cmd = BOOT_CMD_ENTER_FLASHING;
    BOOT_HANDSHAKE->param0 = subFunctionByte;
    BOOT_HANDSHAKE->param1 = 0U;
    Mcu_PerformReset();
}

void Uds_Init(Uds_RoleType role, uint8 initialSession)
{
    gRole = role;
    if(Uds_IsSessionSupportedInRole(initialSession) == TRUE)
    {
        gSession = initialSession;
    }
    else
    {
        gSession = UDS_SESSION_DEFAULT;
    }
    Uds_StopP2sTimer();
    Uds_StopP3sTimer();
    /*a session restored across the reset (Boot flash mode entry) gets its
    P3 timer armed right away, so a silent bus falls back to default*/
    if(gSession != UDS_SESSION_DEFAULT)
    {
        Uds_StartP3sTimer();
    }
    gCurrentService = 0U;
    gNewRequest = FALSE;
    gEcuResetPending = FALSE;
    gResponseFinished = TRUE;
    CanTp_Init();
    CanTp_SetRxIndicationCb(Uds_RxIndication);
    CanTp_SetTxConfirmationCb(Uds_TxConfirmation);
}

void Uds_AnnounceSession(uint8 session)
{
    if(gRole != UDS_ROLE_BOOT)
    {
        return;
    }

    /*no request is pending, so the P2s timer is not armed: the 50 xx goes
    out with the next CanTp_MainFunction tick and Uds_TxConfirmation
    finishes the (empty) service*/
    Uds_SendSessionResponse(session);
}

void Uds_MainFunction(void)
{
    CanTp_MainFunction();

    Uds_P2sTimerCheck();
    Uds_P3sTimerCheck();
    Uds_PendingRepeatCheck();
}

uint8 Uds_GetSession(void)
{
    return gSession;
}

void Uds_SendRsp(const uint8* data, uint16 length)
{
    if((data == NULL_PTR) || (length == 0U))
    {
        Uds_ServiceFinish();
        return;
    }

    gResponseFinished = FALSE;
    if(CanTp_Send(CAN_TP_TX_PDU_ID, data, length) != E_OK)
    {
        Uds_ServiceFinish();
        return;
    }
}

static void Uds_TxConfirmation(PduIdType pduId)
{
    if(pduId == CAN_TP_TX_PDU_ID)
    {
        Uds_ServiceFinish();

        /*ECUReset: the positive response is now on the bus, safe to reset*/
        if(gEcuResetPending == TRUE)
        {
            gEcuResetPending = FALSE;
            Mcu_PerformReset();
        }
    }
}

void Uds_ServiceFinish(void)
{
    gCurrentService = 0U;
    gNewRequest = FALSE;
    /*gEcuResetPending is intentionally NOT cleared here: the ECUReset
    pending flag must survive Uds_ServiceFinish() so the reset can fire
    in Uds_TxConfirmation right after this call*/
    gResponseFinished = TRUE;
    Uds_StopP2sTimer();
    if(gSession == UDS_SESSION_DEFAULT)
    {
        Uds_StopP3sTimer();
    }
    else
    {
        Uds_StartP3sTimer();
    }
}

void Uds_PendingStart(void)
{
    uint8 response[3U];

    gPendingService = gCurrentService;
    gPendingActive = TRUE;
    gPendingRepeatTimerMs = UDS_PENDING_REPEAT_PERIOD_MS;
    /*the job owner owns the response now: the P2s expiry must not
    fire Uds_ServiceFinish underneath the running job (P3 is gated
    separately in Uds_P3sTimerCheck)*/
    Uds_StopP2sTimer();
    response[0U] = 0x7FU;
    response[1U] = gPendingService;
    response[2U] = UDS_NEG_RESPONSE_RESPONSE_PENDING;
    Uds_SendRsp(response, 3U);
}

void Uds_SendPendingFinal(const uint8* data, uint16 length)
{
    gPendingActive = FALSE;
    gPendingRepeatTimerMs = 0U;
    if(length > 0U)
    {
        Uds_SendRsp(data, length);
    }
    else
    {
        Uds_ServiceFinish();
    }
}

boolean Uds_PendingIsActive(void)
{
    return gPendingActive;
}

void Uds_SetPendingCancelCb(void (*cancelCb)(void))
{
    gPendingCancelCb = cancelCb;
}

static void Uds_PendingCancel(void)
{
    gPendingActive = FALSE;
    gPendingRepeatTimerMs = 0U;
    if(gPendingCancelCb != NULL_PTR)
    {
        gPendingCancelCb();
    }
}

static void Uds_PendingRepeatCheck(void)
{
    uint8 response[3U];

    if(gPendingActive == TRUE)
    {
        if(gPendingRepeatTimerMs > UDS_MAIN_FUNCTION_PERIOD_MS)
        {
            gPendingRepeatTimerMs -= UDS_MAIN_FUNCTION_PERIOD_MS;
        }
        else
        {
            gPendingRepeatTimerMs = UDS_PENDING_REPEAT_PERIOD_MS;
            response[0U] = 0x7FU;
            response[1U] = gPendingService;
            response[2U] = UDS_NEG_RESPONSE_RESPONSE_PENDING;
            Uds_SendRsp(response, 3U);
        }
    }
}

void Uds_RxIndication(PduIdType pduId, const uint8* data, uint16 length)
{
    const Uds_ServiceTableType* service;

    (void)pduId;
    if((data == NULL_PTR) || (length == 0U))
    {
        return;
    }

    if(gPendingActive == TRUE)
    {
        /*new request interrupts a pending job: cancel it through the
        registered Fl callback, the new request is processed below*/
        Uds_PendingCancel();
    }

    gCurrentService = data[0U];
    gNewRequest = TRUE;
    gResponseFinished = FALSE;
    CanTp_AbortTransmission();
    Uds_StartP2sTimer();

    service = Uds_FindService(data[0U]);
    if(service == NULL_PTR)
    {
        Uds_SendNegative(data[0U], UDS_NEG_RESPONSE_SERVICE_NOT_SUPPORTED);
        return;
    }

    if(Uds_IsSessionSupported(service) == FALSE)
    {
        Uds_SendNegative(data[0U], UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED);
        return;
    }

    service->serviceHandler(data, length);
}

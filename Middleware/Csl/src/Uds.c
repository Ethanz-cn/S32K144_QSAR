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

#include "Uds.h"
#include "CanTp.h"

#define UDS_SERVICE_TABLE_SIZE 3U
#define UDS_DID_TABLE_SIZE     4U
#define UDS_DID_RESPONSE_MAX_LENGTH  64U
#define UDS_SUBFUNCTION_MASK   0x7FU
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

static uint8 gSession = UDS_SESSION_DEFAULT;
static uint32 gP2sTimerMs;
static uint32 gP3sTimerMs;
static uint8 gCurrentService;
static boolean gNewRequest;
static boolean gResponseFinished;
static boolean Uds_IsSessionTransitionAllowed(uint8 requestedSession);
static void Uds_TxConfirmation(PduIdType pduId);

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

static void Uds_SendNegative(uint8 serviceId, uint8 responseCode)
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
    if((subFunction < UDS_SESSION_DEFAULT) ||
       (subFunction > UDS_SESSION_EXTENDED))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED);
        return;
    }

    if(Uds_IsSessionTransitionAllowed(subFunction) == FALSE)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR);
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

static boolean Uds_IsSessionTransitionAllowed(uint8 requestedSession)
{
    if(requestedSession == gSession)
    {
        return TRUE;
    }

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

    return FALSE;
}

void Uds_Init(void)
{
    gSession = UDS_SESSION_DEFAULT;
    Uds_StopP2sTimer();
    Uds_StopP3sTimer();
    gCurrentService = 0U;
    gNewRequest = FALSE;
    gResponseFinished = TRUE;
    CanTp_Init();
    CanTp_SetRxIndicationCb(Uds_RxIndication);
    CanTp_SetTxConfirmationCb(Uds_TxConfirmation);
}

void Uds_MainFunction(void)
{
    CanTp_MainFunction();

    Uds_P2sTimerCheck();
    Uds_P3sTimerCheck();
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
    }
}

void Uds_ServiceFinish(void)
{
    gCurrentService = 0U;
    gNewRequest = FALSE;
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

void Uds_RxIndication(PduIdType pduId, const uint8* data, uint16 length)
{
    const Uds_ServiceTableType* service;

    (void)pduId;
    if((data == NULL_PTR) || (length == 0U))
    {
        return;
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

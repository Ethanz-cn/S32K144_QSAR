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

#define UDS_SERVICE_TABLE_SIZE 1U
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
static uint32 gSessionTimerMs;
static uint8 gCurrentService;
static boolean gNewRequest;
static boolean gResponseFinished;
static boolean Uds_IsSessionTransitionAllowed(uint8 requestedSession);

static void Uds_SendNegative(uint8 serviceId, uint8 responseCode)
{
    uint8 response[3U] = {0x7FU, serviceId, responseCode};
    Uds_SendRsp(response, 3U);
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
    gSessionTimerMs = 0U;
    if((request[1U] & UDS_SUPPRESS_RESPONSE) == 0U)
    {
        Uds_SendSessionResponse(subFunction);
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
    gSessionTimerMs = 0U;
    gCurrentService = 0U;
    gNewRequest = FALSE;
    gResponseFinished = TRUE;
    CanTp_Init();
    CanTp_SetRxIndicationCb(Uds_RxIndication);
}

void Uds_MainFunction(void)
{
    CanTp_MainFunction();

    if(gSession != UDS_SESSION_DEFAULT)
    {
        if(gSessionTimerMs + UDS_MAIN_FUNCTION_PERIOD_MS < UDS_S3_SERVER_TIMEOUT_MS)
        {
            gSessionTimerMs += UDS_MAIN_FUNCTION_PERIOD_MS;
        }
        else
        {
            gSession = UDS_SESSION_DEFAULT;
            gSessionTimerMs = 0U;
        }
    }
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

    Uds_ServiceFinish();
}

void Uds_ServiceFinish(void)
{
    gCurrentService = 0U;
    gNewRequest = FALSE;
    gResponseFinished = TRUE;
    gSessionTimerMs = 0U;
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
    gSessionTimerMs = 0U;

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

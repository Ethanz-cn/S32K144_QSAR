/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: uds_did.c
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: App-owned UDS DID services (22/2E) with external flash
 *              (W25Q64) persistence. Reads are served from the RAM cache
 *              (kept current by 2E); writes update the cache immediately,
 *              answer 7F 2E 78 and commit the record to flash from
 *              UdsDid_MainFunction - the positive 6E only goes out after
 *              the read-back verified record. Reset before the commit
 *              finishes loses the value (the 78 told the tester so).
 *-----------------------------------------------------------------------------
 */

#include "uds_did.h"
#include "Uds.h"
#include "ext_flash.h"
#include "w25qxx.h"
#include "Crc32.h"
#include <string.h>

#define UDSDID_TABLE_SIZE            4U
#define UDSDID_RESPONSE_MAX_LEN      64U

/*----external flash record: one entry at the start of sector 2----
sector 1 is the W25Qxx validation area (ext_flash.c). 4KB erase per 2E
commit: diagnostics-rate writes, no wear concern on 100k-cycle sectors*/
#define UDSDID_RECORD_ADDR           0x00020000UL
#define UDSDID_RECORD_MAGIC          0x44534455UL   /*"UDSD"*/
#define UDSDID_FORMAT_VERSION        1U
#define UDSDID_RETRY_MAX             3U

/*the blob is every writable DID of the table, in table order*/
#define UDSDID_PAYLOAD_LEN           (4U + 16U)

typedef struct
{
    uint32 magic;
    uint16 formatVersion;
    uint16 payloadLength;
    uint32 crc;
    uint8 payload[UDSDID_PAYLOAD_LEN];
} UdsDid_RecordType; /*naturally aligned, packs to 32 bytes*/

typedef struct
{
    uint16 did;
    uint16 dataLength;
    const uint8* readData;
    uint8* writeData; /*NULL_PTR = read-only*/
} UdsDid_TableType;

static const uint8 gVinData[17U] =
{
    'S', '3', '2', 'K', '1', '4', '4', '-', 'Q', 'S', 'A', 'R', '-', '0', '0', '0', '1'
};

static const uint8 gHwData[4U] =
{
    'H', 'W', '0', '1'
};

/*writable DID caches: compiled-in defaults are used until a valid flash
record restores them (first 2E on a fresh chip writes the record)*/
static uint8 gEcuVersion[4U] = {'1', '.', '0', '0'};
static uint8 gCalibrationData[16U] =
{
    0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x07U,
    0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU, 0x0FU
};

static const UdsDid_TableType gDidTable[UDSDID_TABLE_SIZE] =
{
    {UDS_DID_VIN, sizeof(gVinData), gVinData, NULL_PTR},
    {UDS_DID_HARDWARE_VERSION, sizeof(gHwData), gHwData, NULL_PTR},
    {UDS_DID_ECU_VERSION, sizeof(gEcuVersion), gEcuVersion, gEcuVersion},
    {UDS_DID_CALIBRATION_DATA, sizeof(gCalibrationData), gCalibrationData, gCalibrationData}
};

static uint8 gResponse[UDSDID_RESPONSE_MAX_LEN];

/*----persist job state (5ms task only)----*/
static boolean sChipOk;      /*W25Q64 answered at init*/
static boolean sDirty;       /*RAM cache not yet in flash*/
static boolean sPendingMode; /*a 78-pending 2E waits for the final response*/
static boolean sJobRunning;  /*erase+program+verify in progress*/
static uint8 sRetryCount;
static uint8 sFinalResponse[3U]; /*prepared 6E <didHi> <didLo>*/

static const UdsDid_TableType* UdsDid_FindDid(uint16 did);
static boolean UdsDid_GetBlob(uint8* buf, uint16 len);
static boolean UdsDid_SetBlob(const uint8* buf, uint16 len);
static void UdsDid_Cancel(void);

static const UdsDid_TableType* UdsDid_FindDid(uint16 did)
{
    uint8 index;

    for(index = 0U; index < UDSDID_TABLE_SIZE; index++)
    {
        if(gDidTable[index].did == did)
        {
            return &gDidTable[index];
        }
    }

    return NULL_PTR;
}

/*the writable-DID blob in table order (ECU version, calibration data)*/
static boolean UdsDid_GetBlob(uint8* buf, uint16 len)
{
    uint8 index;
    uint16 offset = 0U;

    if(len != UDSDID_PAYLOAD_LEN)
    {
        return FALSE;
    }

    for(index = 0U; index < UDSDID_TABLE_SIZE; index++)
    {
        if(gDidTable[index].writeData != NULL_PTR)
        {
            (void)memcpy(&buf[offset], gDidTable[index].writeData, gDidTable[index].dataLength);
            offset = (uint16)(offset + gDidTable[index].dataLength);
        }
    }

    return (offset == len) ? TRUE : FALSE;
}

static boolean UdsDid_SetBlob(const uint8* buf, uint16 len)
{
    uint8 index;
    uint16 offset = 0U;

    if(len != UDSDID_PAYLOAD_LEN)
    {
        return FALSE;
    }

    for(index = 0U; index < UDSDID_TABLE_SIZE; index++)
    {
        if(gDidTable[index].writeData != NULL_PTR)
        {
            (void)memcpy(gDidTable[index].writeData, &buf[offset], gDidTable[index].dataLength);
            offset = (uint16)(offset + gDidTable[index].dataLength);
        }
    }

    return (offset == len) ? TRUE : FALSE;
}

void UdsDid_Init(void)
{
    UdsDid_RecordType record;
    const Uds_ServiceHandlerType handlers[2U] =
    {
        UdsDid_ProcessRead22,
        UdsDid_ProcessWrite2E
    };

    sChipOk = FALSE;
    sDirty = FALSE;
    sPendingMode = FALSE;
    sJobRunning = FALSE;
    sRetryCount = 0U;

    Uds_SetDidHandlers(handlers);
    /*the App's only pending-job owner is this module (Fl lives in the Boot),
    so the single Uds cancel slot is ours: a new request while the save is
    pending must not get a stale final response for the old 2E*/
    Uds_SetPendingCancelCb(UdsDid_Cancel);

    sChipOk = (W25QXX_ReadID() == W25Q64) ? TRUE : FALSE;
    if(sChipOk == FALSE)
    {
        /*no flash: reads keep serving the RAM cache, saves will fail with
        NRC 0x72 after the retries*/
        return;
    }

    if(ExtFlash_Read(UDSDID_RECORD_ADDR, (uint8*)&record, sizeof(UdsDid_RecordType)) != E_OK)
    {
        return;
    }

    if((record.magic != UDSDID_RECORD_MAGIC) ||
       (record.formatVersion != UDSDID_FORMAT_VERSION) ||
       (record.payloadLength != UDSDID_PAYLOAD_LEN))
    {
        /*blank or foreign sector: keep the compiled-in defaults, do NOT
        program them here (no pointless wear before the first real 2E)*/
        return;
    }

    if(Crc32_Calc(record.payload, record.payloadLength) != record.crc)
    {
        /*corrupted record: defaults again, the next 2E rewrites it*/
        return;
    }

    (void)UdsDid_SetBlob(record.payload, record.payloadLength);
}

void UdsDid_ProcessRead22(const uint8* request, uint16 length)
{
    uint16 did;
    const UdsDid_TableType* didEntry;

    if(length != 3U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    did = (uint16)(((uint16)request[1U] << 8U) | request[2U]);
    didEntry = UdsDid_FindDid(did);

    if((didEntry == NULL_PTR) || (didEntry->readData == NULL_PTR))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
        return;
    }

    if((didEntry->dataLength + 3U) > UDSDID_RESPONSE_MAX_LEN)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
        return;
    }

    gResponse[0U] = UDS_SERVICE_READ_DATA_BY_IDENTIFIER + 0x40U;
    gResponse[1U] = request[1U];
    gResponse[2U] = request[2U];
    (void)memcpy(&gResponse[3U], didEntry->readData, didEntry->dataLength);
    Uds_SendRsp(gResponse, (uint16)(didEntry->dataLength + 3U));
}

void UdsDid_ProcessWrite2E(const uint8* request, uint16 length)
{
    uint16 did;
    uint16 dataLength;
    const UdsDid_TableType* didEntry;

    if(length < 4U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    did = (uint16)(((uint16)request[1U] << 8U) | request[2U]);
    dataLength = (uint16)(length - 3U);
    didEntry = UdsDid_FindDid(did);

    if((didEntry == NULL_PTR) || (didEntry->writeData == NULL_PTR) ||
       (dataLength != didEntry->dataLength))
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
        return;
    }

    /*RAM first: 22 reads the new value already while the save runs*/
    (void)memcpy(didEntry->writeData, &request[3U], dataLength);

    /*sector erase is longer than P2: 78 out now (P2s/P3 frozen, repeats
    once per second), the final 6E comes from UdsDid_MainFunction once the
    read-back verified record is in flash - same flow as the Boot's Fl jobs*/
    sFinalResponse[0U] = UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER + 0x40U;
    sFinalResponse[1U] = request[1U];
    sFinalResponse[2U] = request[2U];
    sDirty = TRUE;
    sPendingMode = TRUE;
    sRetryCount = 0U;
    Uds_PendingStart();
}

/*pending-cancel callback (new request while pending): suppress the final
response of the interrupted 2E, keep dirty so the value still lands in
flash via the background retry*/
static void UdsDid_Cancel(void)
{
    sPendingMode = FALSE;
}

void UdsDid_MainFunction(void)
{
    UdsDid_RecordType record;
    UdsDid_RecordType readback;
    Std_ReturnType ret;
    boolean committed = FALSE;

    if((sDirty == FALSE) || (sJobRunning == TRUE))
    {
        return;
    }

    /*the job blocks this task (ExtFlash_Write yields 1ms per erase poll),
    lower-priority tasks keep running; no re-entry: UDS processing sits in
    this same task and resumes after the job*/
    sJobRunning = TRUE;

    ret = E_NOT_OK;
    if(UdsDid_GetBlob(record.payload, UDSDID_PAYLOAD_LEN) == TRUE)
    {
        record.magic = UDSDID_RECORD_MAGIC;
        record.formatVersion = UDSDID_FORMAT_VERSION;
        record.payloadLength = UDSDID_PAYLOAD_LEN;
        record.crc = Crc32_Calc(record.payload, UDSDID_PAYLOAD_LEN);

        ret = ExtFlash_Write(UDSDID_RECORD_ADDR, (const uint8*)&record, sizeof(UdsDid_RecordType));
        if(ret == E_OK)
        {
            /*W25QXX_Write_NoCheck skips the blank verify - read back and
            compare for real confirmation*/
            ret = ExtFlash_Read(UDSDID_RECORD_ADDR, (uint8*)&readback, sizeof(UdsDid_RecordType));
            if((ret == E_OK) &&
               (memcmp(&record, &readback, sizeof(UdsDid_RecordType)) == 0))
            {
                committed = TRUE;
            }
            else
            {
                ret = E_NOT_OK;
            }
        }
    }

    if(committed == TRUE)
    {
        sDirty = FALSE;
        sRetryCount = 0U;
    }
    else
    {
        sRetryCount++;
        if(sRetryCount < UDSDID_RETRY_MAX)
        {
            /*retry on the next pass, the pending service stays armed*/
            sJobRunning = FALSE;
            return;
        }
        /*give up (flash absent/broken): stop retrying, the RAM cache keeps
        the value, the next 2E re-arms the job*/
        sDirty = FALSE;
        sRetryCount = 0U;
    }

    if(sPendingMode == TRUE)
    {
        sPendingMode = FALSE;
        if(committed == TRUE)
        {
            Uds_SendPendingFinal(sFinalResponse, 3U);
        }
        else
        {
            uint8 negative[3U];

            negative[0U] = 0x7FU;
            negative[1U] = UDS_SERVICE_WRITE_DATA_BY_IDENTIFIER;
            negative[2U] = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
            Uds_SendPendingFinal(negative, 3U);
        }
    }

    sJobRunning = FALSE;
}

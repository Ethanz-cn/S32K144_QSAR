/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: Fl.c
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: Flash-download state machine for the downloadable RAM flash
 *              driver (Common/FlashDriverInfo.h) and the App image into
 *              ONE of the two A/B slots (Common/AppSlots.h): erase ledger
 *              with erase-before-program enforcement, 34/36/37
 *              bookkeeping, chunked CRC verification (0x0202) and the
 *              whole-image dependency check (0xFF01) that commits the
 *              activation by appending a journal record to the status
 *              sector (Common/AppSlots.h) - the Boot's reset path stays
 *              read-only. The session starts UNBOUND: the tester first
 *              downloads the driver image to FLASH_DRIVER_BASE through
 *              34/36/37 (RAM path, plain memcpy, no flash backend
 *              involved), validates it (0x0202) and starts it (0xFF02) -
 *              only then is the flash API table bound (Fl_BindDriver via
 *              Fl_StartDriver) and are erase/write/read available. Host
 *              tests bind a stub table the same way. CRC verification
 *              reads the addressed memory directly (flash or RAM - no
 *              flash job is running while a CRC job is active).
 *
 *              31 FF03 readSlotStatus reports both slots' metadata
 *              validity + buildTime and the suggested download target
 *              (Fl_TargetSlot). Anti-brick: an erase request covering the
 *              ONLY metadata-valid slot is refused (NRC 0x22) so the
 *              board always keeps a bootable fallback.
 *
 *              0x36 payloads for flash targets are 8-byte-phrase aligned
 *              through a carry buffer: only complete 8-byte multiples are
 *              programmed per block, the trailing bytes ride along to the
 *              next block and are flushed (FF padded) when 0x37 closes a
 *              complete download. RAM targets bypass the carry machinery
 *              (byte-granular memcpy, 76 right away).
 *-----------------------------------------------------------------------------
 */

#include <string.h>
#include "Fl.h"
#include "Crc32.h"
#include "AppImageInfo.h"
#include "AppSlots.h"
#include "FlashDriverInfo.h"
#include "FlsDrv_Api.h"

/*the bound flash API table. NULL in the firmware until the tester has
downloaded and started the flash driver (0xFF02); the host tests bind a
stub table directly (then init happens in Fl_InitSession)*/
static const FlsDrv_ApiType* gDrvApi;

/*download/ledger slot; the strict flow (one erase, then one contiguous
download closed by 0x37) never needs more than one segment*/
typedef struct
{
    uintptr_t startAddr;    /*full width: keeps the host-test indirection
                            truncation-free (still uint32 on the target)*/
    uint32 length;          /*as declared in 0x34*/
    uint32 received;        /*logical bytes programmed (incl. carry)*/
    uint32 writeCursor;     /*8-byte aligned physical position written*/
    uint8  carryLen;        /*trailing bytes held back (< 8, phrase tail)*/
    boolean programComplete;
    boolean crcValid;
    boolean isRamTarget;    /*flash driver download into SRAM (no erase
                            ledger, no write jobs - plain memcpy)*/
} Fl_SegmentType;

#define FL_SEG_MAX        1U
#define FL_STAGE_SIZE     4224U   /*4095 CanTp payload + 7 carry + round*/
#define FL_CRC_CHUNK      2048U
#define FL_APP_SECTOR     4096U
#define FL_ALIGN_SIZE     8U

/*states*/
typedef enum
{
    FL_STATE_IDLE = 0U,
    FL_STATE_ERASE_PENDING,
    FL_STATE_REQUEST,        /*0x34 accepted, waiting for the first 0x36*/
    FL_STATE_TRANSFER,       /*0x36s flowing*/
    FL_STATE_WRITE_PENDING,  /*driver write job running (0x36 or flush)*/
    FL_STATE_EXIT,           /*0x37 done, waiting for checkMemory*/
    FL_STATE_CRC_PENDING,    /*0x0202 CRC job running*/
    FL_STATE_DEP_PENDING,    /*0xFF01 whole-image job running*/
    FL_STATE_STATUS_ERASE_PENDING, /*status sector full: erase before the
                                    activation record lands (0xFF01 commit)*/
    FL_STATE_STATUS_WRITE_PENDING  /*activation journal record write running*/
} Fl_StateType;

static Fl_StateType gState;
static Fl_SegmentType gSeg[FL_SEG_MAX];
static sint8 gActive;             /*open download slot, -1 = none*/
static boolean gDriverArmed;      /*bound API initialized for the session*/
static uint8 gExpectedCounter;
static uint8 gBlockCounter;       /*counter echoed in the pending 76*/
static uint8 gStageBuf[FL_STAGE_SIZE];
static boolean gFlushOnWriteDone; /*WRITE_PENDING completion = 0x37 flush*/
static uint16 gPendWritable;      /*bytes the running write job covers*/
static uint16 gPendCarryLen;      /*carry after the running job completes*/
static uint32 gJobCrcState;
static uint32 gJobCrcExpected;
static uintptr_t gJobCrcAddr;     /*next address to hash (full width, same
                                  reason as startAddr)*/
static uint32 gJobCrcRemaining;
static uint8 gDepSlot;            /*slot the 0xFF01 dependency check (and the
                                  activation record) is about*/
static uint16 gStatusAppendIdx;   /*journal record slot being written*/

static void Fl_ResetSession(void);
static void Fl_ResetDownload(void);
static uint32 Fl_AlignUp(uint32 value);
static uint32 Fl_AlignDown(uint32 value);
static void Fl_SendJobPositive(const uint8* data, uint16 length);
static void Fl_SendJobNegative(uint8 serviceId, uint8 nrc);
static Fl_CallResultType Fl_StartDriver(uint8* nrc);
static void Fl_CrcPump(void);
static void Fl_DepPump(void);
static void Fl_SendRoutineResponse(uint16 routineId, uint8 resultByte);
static uint32 Fl_GetU32Be(const uint8* data);
static void Fl_PutU32Be(uint8* data, uint32 value);
static void Fl_ReadSlotStatus(uint8* out);
static void Fl_JournalStart(void);
static void Fl_JournalWriteStart(void);

void Fl_BindDriver(const FlsDrv_ApiType* api)
{
    gDrvApi = api;
}

void Fl_InitSession(void)
{
    Fl_ResetSession();
    /*new requests interrupt pending jobs: Uds calls back into Fl_CancelJob*/
    Uds_SetPendingCancelCb(Fl_CancelJob);
    /*a backend bound before session start (host tests) initializes here;
    the firmware enters UNBOUND - the session is armed only after the
    downloaded flash driver has been validated and started (0xFF02), erase/
    write/read answer NRC 0x22 until then*/
    gDriverArmed = (boolean)((gDrvApi != NULL) && (gDrvApi->init() == E_OK));
}

/*Download target rule (31 FF03, spec'd in Fl.h): a metadata-invalid slot is
always the target (factory and recovery cases land there); with both slots
valid the NON-ACTIVE one is targeted so the journal-activated image stays
as the rollback copy. Without a journal (lost status sector) the target is
the OLDER build so the newest image keeps guarding the rollback; equal
buildTimes fall back to slot A (the same build flashed to both slots must
still alternate deterministically).*/
uint8 Fl_TargetSlot(void)
{
    boolean validA = AppSlots_MetaValid(APP_SLOT_A);
    boolean validB = AppSlots_MetaValid(APP_SLOT_B);
    AppSlots_JournalType journal;

    if(validA != validB)
    {
        /*exactly one slot invalid: that one gets the download*/
        return ((validA == TRUE) ? APP_SLOT_B : APP_SLOT_A);
    }
    if(validA == FALSE)
    {
        /*factory start: both slots blank, A is the first target*/
        return APP_SLOT_A;
    }

    AppSlots_JournalRead(&journal);
    if(journal.hasActive == TRUE)
    {
        return (uint8)(journal.active ^ 1U);
    }

    {
        uint32 timeA = AppSlots_Meta(APP_SLOT_A)->buildTime;
        uint32 timeB = AppSlots_Meta(APP_SLOT_B)->buildTime;

        return ((timeA <= timeB) ? APP_SLOT_A : APP_SLOT_B);
    }
}

static void Fl_ResetSession(void)
{
    gState = FL_STATE_IDLE;
    gActive = -1;
    gExpectedCounter = 0U;
    gBlockCounter = 0U;
    gFlushOnWriteDone = FALSE;
    gPendWritable = 0U;
    gPendCarryLen = 0U;
    gJobCrcRemaining = 0U;
    gDepSlot = APP_SLOT_NONE;
    gStatusAppendIdx = 0U;
    gSeg[0U].startAddr = 0U;
    gSeg[0U].length = 0U;
    gSeg[0U].received = 0U;
    gSeg[0U].writeCursor = 0U;
    gSeg[0U].carryLen = 0U;
    gSeg[0U].programComplete = FALSE;
    gSeg[0U].crcValid = FALSE;
    gSeg[0U].isRamTarget = FALSE;
}

static void Fl_ResetDownload(void)
{
    if(gActive >= 0)
    {
        /*keep the erase-ledger flag by clearing only the download progress;
        the slot stays "erased, not programmed" so the tester can retry*/
        gSeg[gActive].received = 0U;
        gSeg[gActive].writeCursor = 0U;
        gSeg[gActive].carryLen = 0U;
        gSeg[gActive].programComplete = FALSE;
        gSeg[gActive].crcValid = FALSE;
    }
    gActive = -1;
    gState = FL_STATE_IDLE;
    gExpectedCounter = 0U;
    gBlockCounter = 0U;
    gFlushOnWriteDone = FALSE;
}

static uint32 Fl_AlignUp(uint32 value)
{
    return ((value + (FL_ALIGN_SIZE - 1U)) & ~((uint32)FL_ALIGN_SIZE - 1U));
}

static uint32 Fl_AlignDown(uint32 value)
{
    return (value & ~((uint32)FL_ALIGN_SIZE - 1U));
}

static void Fl_SendJobPositive(const uint8* data, uint16 length)
{
    Uds_SendPendingFinal(data, length);
}

static void Fl_SendJobNegative(uint8 serviceId, uint8 nrc)
{
    uint8 response[3U];

    response[0U] = 0x7FU;
    response[1U] = serviceId;
    response[2U] = nrc;
    Uds_SendPendingFinal(response, 3U);
}

static void Fl_SendRoutineResponse(uint16 routineId, uint8 resultByte)
{
    uint8 response[5U];

    response[0U] = UDS_SERVICE_ROUTINE_CONTROL + 0x40U;
    response[1U] = UDS_ROUTINE_SUB_FUNCTION_START;
    response[2U] = (uint8)(routineId >> 8U);
    response[3U] = (uint8)(routineId & 0xFFU);
    response[4U] = resultByte;
    Fl_SendJobPositive(response, 5U);
}

Fl_CallResultType Fl_EraseRoutine(uintptr_t addr, uint32 len, uint8* nrc)
{
    boolean validA;
    boolean validB;
    uint8 slot;

    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if(gDriverArmed == FALSE)
    {
        /*erase runs through the bound flash API: not available before it
        initialized successfully*/
        *nrc = UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT;
        return FL_REJECTED;
    }
    if(gState != FL_STATE_IDLE)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    /*one A/B slot only (Common/AppSlots.h), sector aligned: a range spanning
    both slots (or touching the Fls test area / status sector) is refused -
    the tester erases and downloads slot-wise, 31 FF03 names the target*/
    slot = AppSlots_OfAddr((uint32)addr);
    if((len == 0U) || ((len % FL_APP_SECTOR) != 0U) ||
       ((addr % FL_APP_SECTOR) != 0U) ||
       (slot == APP_SLOT_NONE) ||
       (len > (gAppSlots[slot].end - gAppSlots[slot].base)) ||
       ((addr + len) > gAppSlots[slot].end))
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }
    /*anti-brick: the only metadata-valid slot must stay - erasing it would
    leave the board without any bootable image and without a rollback copy.
    All-blank (factory) or both-valid boards erase freely; the tester gets
    the slot states from 31 FF03 first.*/
    validA = AppSlots_MetaValid(APP_SLOT_A);
    validB = AppSlots_MetaValid(APP_SLOT_B);
    if(((validA == TRUE) && (validB == FALSE) && (slot == APP_SLOT_A)) ||
       ((validB == TRUE) && (validA == FALSE) && (slot == APP_SLOT_B)))
    {
        *nrc = UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT;
        return FL_REJECTED;
    }
    if((gDrvApi->erase == NULL_PTR) ||
       (gDrvApi->erase(addr, len) != E_OK))
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }

    /*the new range replaces the ledger: once another erase command touched
    the flash, prior erased segments can no longer be trusted*/
    gSeg[0U].startAddr = addr;
    gSeg[0U].length = len;
    gSeg[0U].received = 0U;
    gSeg[0U].writeCursor = 0U;
    gSeg[0U].carryLen = 0U;
    gSeg[0U].programComplete = FALSE;
    gSeg[0U].crcValid = FALSE;
    gSeg[0U].isRamTarget = FALSE;
    gState = FL_STATE_ERASE_PENDING;
    return FL_JOB_STARTED;
}

Fl_CallResultType Fl_DownloadRequest(uintptr_t addr, uint32 len, uint8* nrc)
{
    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if(len == 0U)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }
    if(gState != FL_STATE_IDLE)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }

    /*RAM target: the flash driver image (Common/FlashDriverInfo.h) is
    downloaded before any flash backend exists - it lands via plain memcpy
    and needs no erase ledger. The image must start exactly at the driver
    base (the header is validated there at 0xFF02) and fit the area. A
    re-download while a driver is already running would corrupt executing
    code, so an armed session refuses here.*/
    if(addr == FLASH_DRIVER_BASE)
    {
        if(gDriverArmed == TRUE)
        {
            *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
            return FL_REJECTED;
        }
        if((len < FLASH_DRIVER_MIN_IMAGE) ||
           (len > FLASH_DRIVER_AREA_SIZE))
        {
            *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
            return FL_REJECTED;
        }
        gSeg[0U].startAddr = addr;
        gSeg[0U].length = len;
        gSeg[0U].received = 0U;
        gSeg[0U].writeCursor = 0U;
        gSeg[0U].carryLen = 0U;
        gSeg[0U].programComplete = FALSE;
        gSeg[0U].crcValid = FALSE;
        gSeg[0U].isRamTarget = TRUE;
        gActive = 0U;
        gExpectedCounter = 0x01U;
        gState = FL_STATE_REQUEST;
        return FL_ACCEPTED;
    }

    /*App region only: the start must be sector aligned (no front padding)
    and the range must match an erased, untouched ledger entry exactly,
    otherwise NRC 0x70 (upload-download-not-accepted)*/
    if((addr != gSeg[0U].startAddr) ||
       (len != gSeg[0U].length) ||
       (gSeg[0U].received != 0U))
    {
        *nrc = UDS_NEG_RESPONSE_UPLOAD_DOWNLOAD_NOT_ACCEPTED;
        return FL_REJECTED;
    }

    gActive = 0U;
    gExpectedCounter = 0x01U;
    gState = FL_STATE_REQUEST;
    return FL_ACCEPTED;
}

Fl_CallResultType Fl_TransferData(uint8 blockCounter, const uint8* data, uint16 length, uint8* nrc)
{
    Fl_SegmentType* seg;
    uint32 total;
    uint32 writable;

    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if((gState != FL_STATE_REQUEST) && (gState != FL_STATE_TRANSFER))
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    if(gActive < 0)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    seg = &gSeg[gActive];

    if(blockCounter != gExpectedCounter)
    {
        /*wrong sequence: the whole download is scrapped*/
        Fl_ResetDownload();
        *nrc = UDS_NEG_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER;
        return FL_REJECTED;
    }
    if((length == 0U) || ((seg->received + (uint32)length) > seg->length))
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }

    if(seg->isRamTarget == TRUE)
    {
        /*RAM download (flash driver image): byte-granular copy, no phrase
        alignment, no carry machinery, no driver job - the positive 76
        goes out right away*/
        (void)memcpy((void*)(seg->startAddr + seg->received), data, (size_t)length);
        seg->received += (uint32)length;
        gExpectedCounter = (uint8)(blockCounter + 1U);
        gBlockCounter = blockCounter;
        gState = FL_STATE_TRANSFER;
        return FL_ACCEPTED;
    }

    /*carry buffer + phrase-aligned write jobs. The job source is
    gStageBuf, so the carry shift happens only after the job completes
    (the tester waits for the 76 before sending the next block)*/
    total = (uint32)seg->carryLen + (uint32)length;
    if(total > FL_STAGE_SIZE)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }
    (void)memcpy(&gStageBuf[seg->carryLen], data, (size_t)length);
    writable = Fl_AlignDown(total);

    if(writable > 0U)
    {
        uint32 target = Fl_AlignDown(seg->startAddr) + seg->writeCursor;

    if((gDrvApi->write == NULL_PTR) ||
       (gDrvApi->write(target, gStageBuf, writable) != E_OK))
        {
            *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
            return FL_REJECTED;
        }
    }
    else if(gDrvApi->write == NULL_PTR)
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }
    else
    {
        /*nothing phrase-aligned yet: no job, positive 76 goes out now*/
    }

    seg->received += length;
    gPendWritable = (uint16)writable;
    gPendCarryLen = (uint16)(total - writable);
    gExpectedCounter = (uint8)(blockCounter + 1U);
    gBlockCounter = blockCounter;
    gFlushOnWriteDone = FALSE;
    gState = ((writable > 0U) ? FL_STATE_WRITE_PENDING : FL_STATE_TRANSFER);
    return ((writable > 0U) ? FL_JOB_STARTED : FL_ACCEPTED);
}

Fl_CallResultType Fl_ExitTransfer(uint8* nrc)
{
    Fl_SegmentType* seg;

    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if((gState != FL_STATE_REQUEST) && (gState != FL_STATE_TRANSFER))
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    if(gActive < 0)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    seg = &gSeg[gActive];

    if(seg->received != seg->length)
    {
        /*incomplete transfer: silently reset, the tester still gets
        its 0x77*/
        Fl_ResetDownload();
        return FL_ACCEPTED;
    }

    if(seg->isRamTarget == TRUE)
    {
        /*RAM download complete: no phrase tail to flush, the segment is
        ready for the 0x0202 checksum and the 0xFF02 start*/
        seg->programComplete = TRUE;
        gActive = -1;
        gState = FL_STATE_EXIT;
        return FL_ACCEPTED;
    }

    if(seg->carryLen == 0U)
    {
        seg->programComplete = TRUE;
        gActive = -1;
        gState = FL_STATE_EXIT;
        return FL_ACCEPTED;
    }

    /*flush the phrase tail: FF-pad the carry to 8 bytes. The pad lands in
    the erased sector behind the image data - harmless, and the CRC range
    [start, start+received) is not touched*/
    (void)memset(&gStageBuf[seg->carryLen], 0xFFU,
                 (size_t)(FL_ALIGN_SIZE - seg->carryLen));
    if((gDrvApi->write == NULL_PTR) ||
       (gDrvApi->write(Fl_AlignDown(seg->startAddr) + seg->writeCursor,
                       gStageBuf, FL_ALIGN_SIZE) != E_OK))
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }
    gPendWritable = FL_ALIGN_SIZE;
    gPendCarryLen = 0U;
    gFlushOnWriteDone = TRUE;
    gState = FL_STATE_WRITE_PENDING;
    return FL_JOB_STARTED;
}

Fl_CallResultType Fl_CheckMemory(uintptr_t addr, uint32 len, uint32 crc, uint8* nrc)
{
    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if(gState != FL_STATE_EXIT)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    if(crc == 0U)
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }
    if((addr != gSeg[0U].startAddr) ||
       (len != gSeg[0U].received) ||
       (gSeg[0U].programComplete == FALSE))
    {
        *nrc = UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE;
        return FL_REJECTED;
    }

    /*CRC over the addressed memory (RAM for the flash driver download,
    memory-mapped flash for the App): no erase/write job can be running
    while a CRC job is active (single state machine), so plain CPU reads
    are valid - no driver round-trip needed. The pump branches on the
    segment target (seg->isRamTarget).*/
    Crc32_Init(&gJobCrcState);
    gJobCrcExpected = crc;
    gJobCrcAddr = addr;
    gJobCrcRemaining = len;
    gState = FL_STATE_CRC_PENDING;
    return FL_JOB_STARTED;
}

Fl_CallResultType Fl_DependencyRoutine(uint8* nrc)
{
    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if(gDriverArmed == FALSE)
    {
        *nrc = UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT;
        return FL_REJECTED;
    }
    if((gSeg[0U].programComplete == FALSE) ||
       (gSeg[0U].crcValid == FALSE))
    {
        /*an incomplete block chain fails right away - positive
        response with the FAIL result record*/
        Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
        return FL_ACCEPTED;
    }

    /*the check (and, on pass, the activation record) targets the slot that
    carries the closed download segment*/
    gDepSlot = AppSlots_OfAddr((uint32)gSeg[0U].startAddr);
    if(gDepSlot == APP_SLOT_NONE)
    {
        Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
        return FL_ACCEPTED;
    }

    Crc32_Init(&gJobCrcState);
    gJobCrcAddr = gAppSlots[gDepSlot].base;
    gJobCrcRemaining = (AppSlots_MetaPhys(gDepSlot) - gAppSlots[gDepSlot].base);
    gState = FL_STATE_DEP_PENDING;
    return FL_JOB_STARTED;
}

/*0x31 0xFF02 startFlashDriver: validate the downloaded RAM image
(Common/FlashDriverInfo.h) - header magic/version, received == imageSize,
whole-image CRC over [BASE+32, BASE+imageSize) - then bind its API table
and initialize the driver. From here the session is armed and every flash
job runs inside the downloaded image. Synchronous: header + CRC cost
microseconds, the positive response is sent by the caller right away.
Accepted straight after the 0x37 close (FL_STATE_EXIT) or after a 0x0202
(IDLE) - the validation here is the complete integrity gate either way.
The closed segment is consumed once validation starts: a failed start
always requires a fresh download (programComplete=FALSE blocks a retry).
The RAM segment's crcValid flag is left alone - the App flow (erase ->
download -> 0x0202 -> 0xFF01) starts from scratch after this.*/
static Fl_CallResultType Fl_StartDriver(uint8* nrc)
{
    const FlashDriverInfoType* info = (const FlashDriverInfoType*)(uintptr_t)FLASH_DRIVER_BASE;
    const FlashDriver_ApiRefType* apiRef;
    const FlsDrv_ApiType* api;
    uint32 crc;

    *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;

    if((gDriverArmed == TRUE) ||
       ((gState != FL_STATE_IDLE) && (gState != FL_STATE_EXIT)))
    {
        /*already running, or a download/erase job is mid-flight*/
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }
    if((gSeg[0U].isRamTarget == FALSE) ||
       (gSeg[0U].programComplete == FALSE))
    {
        /*no complete flash driver download to start*/
        *nrc = UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR;
        return FL_REJECTED;
    }

    /*consume the closed segment now: every failure below requires the
    tester to re-download (a fresh 34 is only accepted from IDLE)*/
    gState = FL_STATE_IDLE;
    gActive = -1;
    gSeg[0U].programComplete = FALSE;

    if((info->magic != FLASH_DRIVER_MAGIC) ||
       (info->version != FLASH_DRIVER_VERSION) ||
       (info->imageSize != gSeg[0U].received) ||
       (info->imageSize <= FLASH_DRIVER_INFO_SIZE) ||
       (info->imageSize > FLASH_DRIVER_AREA_SIZE))
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }

    crc = Crc32_Calc((const uint8*)(FLASH_DRIVER_BASE + FLASH_DRIVER_INFO_SIZE),
                     (info->imageSize - FLASH_DRIVER_INFO_SIZE));
    if(crc != info->crc32)
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }

    apiRef = (const FlashDriver_ApiRefType*)(uintptr_t)
             (FLASH_DRIVER_BASE + FLASH_DRIVER_APIREF_OFFSET);
    api = apiRef->api;
    if((api == NULL_PTR) ||
       (api->init == NULL_PTR) || (api->erase == NULL_PTR) ||
       (api->write == NULL_PTR) || (api->read == NULL_PTR) ||
       (api->mainFunction == NULL_PTR) || (api->getJobResult == NULL_PTR) ||
       (api->cancel == NULL_PTR))
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }
    if(api->init() != E_OK)
    {
        *nrc = UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE;
        return FL_REJECTED;
    }

    gDrvApi = api;
    gDriverArmed = TRUE;
    Fl_SendRoutineResponse(UDS_ROUTINE_START_FLASH_DRIVER, FL_RESULT_PASS);
    return FL_ACCEPTED;
}

void Fl_MainFunction(void)
{
    FlsDrv_JobResultType result;

    if(gState == FL_STATE_ERASE_PENDING)
    {
        gDrvApi->mainFunction();
        result = gDrvApi->getJobResult();
        if(result == FLSDRV_JOB_OK)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_ERASE_MEMORY, FL_RESULT_PASS);
        }
        else if(result == FLSDRV_JOB_FAILED)
        {
            /*erase failed: the ledger is scrapped, the session restarts
            clean (the bound API stays initialized)*/
            Fl_ResetSession();
            Fl_SendJobNegative(UDS_SERVICE_ROUTINE_CONTROL, UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
        }
        else
        {
            /*pending*/
        }
    }
    else if(gState == FL_STATE_WRITE_PENDING)
    {
        Fl_SegmentType* seg = &gSeg[0U];

        gDrvApi->mainFunction();
        result = gDrvApi->getJobResult();
        if(result == FLSDRV_JOB_OK)
        {
            if(gFlushOnWriteDone == TRUE)
            {
                /*the 0x37 flush write finished: download closed*/
                seg->writeCursor += gPendWritable;
                seg->carryLen = 0U;
                seg->programComplete = TRUE;
                gFlushOnWriteDone = FALSE;
                gActive = -1;
                gState = FL_STATE_EXIT;
                {
                    uint8 response[1U];
                    response[0U] = UDS_SERVICE_REQUEST_TRANSFER_EXIT + 0x40U;
                    Fl_SendJobPositive(response, 1U);
                }
            }
            else
            {
                uint8 response[2U];

                seg->writeCursor += gPendWritable;
                seg->carryLen = (uint8)gPendCarryLen;
                if(seg->carryLen > 0U)
                {
                    /*shift the held-back tail to the stage front for the
                    next block (the job has consumed the head already)*/
                    (void)memmove(gStageBuf, &gStageBuf[gPendWritable], seg->carryLen);
                }
                response[0U] = UDS_SERVICE_TRANSFER_DATA + 0x40U;
                response[1U] = gBlockCounter;
                gState = FL_STATE_TRANSFER;
                Fl_SendJobPositive(response, 2U);
            }
        }
        else if(result == FLSDRV_JOB_FAILED)
        {
            if(gFlushOnWriteDone == TRUE)
            {
                gFlushOnWriteDone = FALSE;
                Fl_ResetDownload();
                Fl_SendJobNegative(UDS_SERVICE_REQUEST_TRANSFER_EXIT, UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
            }
            else
            {
                Fl_ResetDownload();
                Fl_SendJobNegative(UDS_SERVICE_TRANSFER_DATA, UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
            }
        }
        else
        {
            /*pending*/
        }
    }
    else if(gState == FL_STATE_CRC_PENDING)
    {
        Fl_CrcPump();
    }
    else if(gState == FL_STATE_DEP_PENDING)
    {
        Fl_DepPump();
    }
    else if(gState == FL_STATE_STATUS_ERASE_PENDING)
    {
        /*status sector was full: once the erase lands, the record goes to
        slot 0 (Fl_JournalStart already reset the append index). A failed
        erase answers FF01 FAIL - the image is verified, but without the
        record the Boot would only find it via the buildTime fallback.*/
        gDrvApi->mainFunction();
        result = gDrvApi->getJobResult();
        if(result == FLSDRV_JOB_OK)
        {
            Fl_JournalWriteStart();
        }
        else if(result == FLSDRV_JOB_FAILED)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
        }
        else
        {
            /*pending*/
        }
    }
    else if(gState == FL_STATE_STATUS_WRITE_PENDING)
    {
        /*activation record write done: NOW the download counts as
        committed and FF01 answers PASS (71 01 FF01 00)*/
        gDrvApi->mainFunction();
        result = gDrvApi->getJobResult();
        if(result == FLSDRV_JOB_OK)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_PASS);
        }
        else if(result == FLSDRV_JOB_FAILED)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
        }
        else
        {
            /*pending*/
        }
    }
    else
    {
        /*idle - nothing to pump*/
    }
}

static void Fl_CrcPump(void)
{
    Fl_SegmentType* seg = &gSeg[0U];
    uint32 chunk;

    if(gJobCrcRemaining == 0U)
    {
        uint32 segCrc = Crc32_Final(&gJobCrcState);
        /*checksum closes the download cycle: back to IDLE so the next
        0x34 / erase request is accepted*/
        gState = FL_STATE_IDLE;
        gActive = -1;

        seg->crcValid = (boolean)((segCrc == gJobCrcExpected) ? TRUE : FALSE);
        Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_MEMORY,
                               ((seg->crcValid == TRUE) ? FL_RESULT_PASS : FL_RESULT_FAIL));
        return;
    }

    /*hash the addressed memory: chunked so the main loop stays responsive
    between chunks. RAM targets read directly (no flash backend needed for
    the driver download checksum), flash targets go through the bound
    synchronous read*/
    chunk = (gJobCrcRemaining > FL_CRC_CHUNK) ? FL_CRC_CHUNK : gJobCrcRemaining;
    if(seg->isRamTarget == TRUE)
    {
        (void)memcpy(gStageBuf, (const void*)gJobCrcAddr, (size_t)chunk);
    }
    else if((gDrvApi->read == NULL_PTR) ||
            (gDrvApi->read((uint32)gJobCrcAddr, gStageBuf, chunk) != E_OK))
    {
        gState = FL_STATE_IDLE;
        gActive = -1;
        Fl_SendJobNegative(UDS_SERVICE_ROUTINE_CONTROL, UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
        return;
    }
    Crc32_Update(&gJobCrcState, gStageBuf, chunk);
    gJobCrcAddr += chunk;
    gJobCrcRemaining -= chunk;
}

static void Fl_DepPump(void)
{
    uint32 chunk;

    if(gJobCrcRemaining == 0U)
    {
        uint32 imageCrc = Crc32_Final(&gJobCrcState);
        if(imageCrc != gJobCrcExpected)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
            return;
        }
        /*whole-image CRC matches: COMMIT the activation - append the journal
        record (active = the slot just verified) through the driver, then the
        FF01 PASS goes out when the write job is done (the reset path only
        ever reads the status sector, this write here is the single writer).
        A journal write failure answers FAIL: the image is fine, but the
        Boot would fall back to the buildTime heuristic instead of a record.*/
        Fl_JournalStart();
        return;
    }

    if(gJobCrcAddr == gAppSlots[gDepSlot].base)
    {
        /*first pass: full metadata validity - exactly what the Boot's reset
        path will demand (magic/version/imageEnd + metaCrc over the block).
        The CRC range stops at the info block; metaCrc protects the block
        itself, crc32 below carries the expected whole-image value*/
        if(AppSlots_MetaValid(gDepSlot) == FALSE)
        {
            gState = FL_STATE_IDLE;
            Fl_SendRoutineResponse(UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES, FL_RESULT_FAIL);
            return;
        }
        gJobCrcExpected = AppSlots_Meta(gDepSlot)->crc32;
    }

    /*hash through the bound read (see Fl_CrcPump)*/
    chunk = (gJobCrcRemaining > FL_CRC_CHUNK) ? FL_CRC_CHUNK : gJobCrcRemaining;
    if((gDrvApi->read == NULL_PTR) ||
       (gDrvApi->read((uint32)gJobCrcAddr, gStageBuf, chunk) != E_OK))
    {
        gState = FL_STATE_IDLE;
        Fl_SendJobNegative(UDS_SERVICE_ROUTINE_CONTROL, UDS_NEG_RESPONSE_GENERAL_PROGRAMMING_FAILURE);
        return;
    }
    Crc32_Update(&gJobCrcState, gStageBuf, chunk);
    gJobCrcAddr += chunk;
    gJobCrcRemaining -= chunk;
}

/*0xFF01 commit step 1: find the journal append position in the status
sector (direct memory reads, no flash job running at this point) and start
either the record write or - when the sector is full - the whole-sector
erase first ("write-full then erase": a power cut in between just loses the
not-yet-committed record, the Boot falls back to the buildTime heuristic).*/
static void Fl_JournalStart(void)
{
    AppSlots_JournalType journal;

    AppSlots_JournalRead(&journal);
    if(journal.appendIndex >= APP_STATUS_REC_COUNT)
    {
        gStatusAppendIdx = 0U;
        (void)gDrvApi->erase(APP_STATUS_SECTOR_ADDR, APP_STATUS_SECTOR_SIZE);
        gState = FL_STATE_STATUS_ERASE_PENDING;
        return;
    }
    gStatusAppendIdx = journal.appendIndex;
    Fl_JournalWriteStart();
}

/*0xFF01 commit step 2: stage the 16-byte record (magic + active slot +
record CRC, Common/AppSlots.h) and start the driver write job - 16 bytes at
a 16-byte boundary are two clean 8-byte phrases, so a power cut mid-write
can only tear the CRC check of that one record, never an older one. The
record stages in a uint32 array: AppSlots_RecordBuild writes the fields in
place, so the buffer must carry uint32 alignment (gStageBuf is a byte
array and guarantees none).*/
static void Fl_JournalWriteStart(void)
{
    static uint32 journalRec[APP_STATUS_REC_SIZE / 4U];   /*uint32-aligned*/
    AppStatusRecordType* rec = (AppStatusRecordType*)journalRec;

    AppSlots_RecordBuild(rec, gDepSlot);
    (void)gDrvApi->write(APP_STATUS_SECTOR_ADDR +
                            ((uint32)gStatusAppendIdx * APP_STATUS_REC_SIZE),
                         (const uint8*)journalRec, APP_STATUS_REC_SIZE);
    gState = FL_STATE_STATUS_WRITE_PENDING;
}

void Fl_CancelJob(void)
{
    if((gState == FL_STATE_ERASE_PENDING) ||
       (gState == FL_STATE_WRITE_PENDING) ||
       (gState == FL_STATE_STATUS_ERASE_PENDING) ||
       (gState == FL_STATE_STATUS_WRITE_PENDING))
    {
        if(gDriverArmed == TRUE)
        {
            gDrvApi->cancel();
        }
    }
    /*a cancelled erase can leave partially erased sectors behind: scrap the
    whole ledger and download state, the tester restarts the sequence. The
    bound API stays initialized - no re-download/re-arm needed*/
    Fl_ResetSession();
}
/*RoutineControl (0x31), start-only: the reprogramming routine table lives
in Fl (erase 0xFF00 / checkMemory 0x0202 / dependency 0xFF01 / startFlashDriver
0xFF02). The suppress bit is deliberately not honored on the flashing
services - the tester sequencing depends on the answers.*/
void Fl_ProcessRoutineControl(const uint8* request, uint16 length)
{
    uint16 routineId;
    uint32 addr;
    uint32 lenValue;
    uint8 nrc;
    Fl_CallResultType callResult;

    if(length < 4U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    if((request[1U] & UDS_SUBFUNCTION_MASK) != UDS_ROUTINE_SUB_FUNCTION_START)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_SUB_FUNCTION_NOT_SUPPORTED);
        return;
    }

    routineId = (uint16)(((uint16)request[2U] << 8U) | (uint16)request[3U]);

    switch(routineId)
    {
        case UDS_ROUTINE_ERASE_MEMORY:
        {
            /*31 01 FF 00 44 addr(4) len(4) = 13 bytes*/
            if(length != 13U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
                return;
            }
            if(request[4U] != 0x44U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
                return;
            }
            addr = Fl_GetU32Be(&request[5U]);
            lenValue = Fl_GetU32Be(&request[9U]);
            callResult = Fl_EraseRoutine(addr, lenValue, &nrc);
            break;
        }
        case UDS_ROUTINE_CHECK_MEMORY:
        {
            /*31 01 02 02 44 addr(4) len(4) crc(4)*/
            uint32 crc;
            if(length != 17U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
                return;
            }
            if(request[4U] != 0x44U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
                return;
            }
            addr = Fl_GetU32Be(&request[5U]);
            lenValue = Fl_GetU32Be(&request[9U]);
            crc = Fl_GetU32Be(&request[13U]);
            callResult = Fl_CheckMemory(addr, lenValue, crc, &nrc);
            break;
        }
        case UDS_ROUTINE_CHECK_PROGRAMMING_DEPENDENCIES:
        {
            /*31 01 FF 01, no options*/
            if(length != 4U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
                return;
            }
            callResult = Fl_DependencyRoutine(&nrc);
            break;
        }
        case UDS_ROUTINE_START_FLASH_DRIVER:
        {
            /*31 01 FF 02, no options*/
            if(length != 4U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
                return;
            }
            callResult = Fl_StartDriver(&nrc);
            break;
        }
        case UDS_ROUTINE_READ_SLOT_STATUS:
        {
            /*31 01 FF 03, no options - pure flash metadata reads, the RAM
            flash driver is NOT needed and no job runs: the 15-byte positive
            response (layout in Fl.h) goes out right away*/
            uint8 response[FL_SLOT_STATUS_RSP_SIZE];

            if(length != 4U)
            {
                Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
                return;
            }
            Fl_ReadSlotStatus(&response[4U]);   /*"71 01 FF 03" + 11-byte record*/
            response[0U] = UDS_SERVICE_ROUTINE_CONTROL + 0x40U;
            response[1U] = UDS_ROUTINE_SUB_FUNCTION_START;
            response[2U] = (uint8)(UDS_ROUTINE_READ_SLOT_STATUS >> 8U);
            response[3U] = (uint8)(UDS_ROUTINE_READ_SLOT_STATUS & 0xFFU);
            Fl_SendJobPositive(response, FL_SLOT_STATUS_RSP_SIZE);
            callResult = FL_ACCEPTED;
            break;
        }
        default:
        {
            Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
            return;
        }
    }

    if(callResult == FL_JOB_STARTED)
    {
        Uds_PendingStart();
    }
    else if(callResult == FL_REJECTED)
    {
        Uds_SendNegative(request[0U], nrc);
    }
    else
    {
        Uds_ServiceFinish();
    }
}

/*RequestDownload (0x34), format 0x44 (4-byte address + 4-byte size).
Addressed at FLASH_DRIVER_BASE this opens the RAM flash driver download,
at an erased App ledger entry the App image download. The positive
response advertises the CanTp limit as maxNumberOfBlockLength.*/
void Fl_ProcessRequestDownload(const uint8* request, uint16 length)
{
    uint32 addr;
    uint32 lenValue;
    uint8 nrc;
    Fl_CallResultType callResult;
    uint8 response[4U];

    if(length != 10U)   /*34 44 addr(4) size(4) - the 0x44 rides at request[1]*/
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    if(request[1U] != 0x44U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);
        return;
    }

    addr = Fl_GetU32Be(&request[2U]);
    lenValue = Fl_GetU32Be(&request[6U]);
    callResult = Fl_DownloadRequest(addr, lenValue, &nrc);

    if(callResult == FL_REJECTED)
    {
        Uds_SendNegative(request[0U], nrc);
    }
    else
    {
        /*74 20 maxNumberOfBlockLength(4095): lengthFormatId 0x20 = one
        length byte, uncompressed. Fl opened the segment already*/
        response[0U] = UDS_SERVICE_REQUEST_DOWNLOAD + 0x40U;
        response[1U] = 0x20U;
        response[2U] = 0x0FU;
        response[3U] = 0xFFU;
        Uds_SendRsp(response, 4U);
    }
}

/*TransferData (0x36): counter byte + payload. App-target payloads become a
driver write job (7F 36 78 .. 76), flash driver image payloads land in RAM
directly (76 right away).*/
void Fl_ProcessTransferData(const uint8* request, uint16 length)
{
    uint8 nrc;
    Fl_CallResultType callResult;

    if(length < 3U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    callResult = Fl_TransferData(request[1U], &request[2U], (uint16)(length - 2U), &nrc);

    if(callResult == FL_JOB_STARTED)
    {
        Uds_PendingStart();
    }
    else if(callResult == FL_REJECTED)
    {
        Uds_SendNegative(request[0U], nrc);
    }
    else
    {
        uint8 response[2U];
        response[0U] = UDS_SERVICE_TRANSFER_DATA + 0x40U;
        response[1U] = request[1U];
        Uds_SendRsp(response, 2U);
    }
}

void Fl_ProcessExitTransfer(const uint8* request, uint16 length)
{
    uint8 nrc;
    Fl_CallResultType callResult;

    if(length != 1U)
    {
        Uds_SendNegative(request[0U], UDS_NEG_RESPONSE_INCORRECT_MESSAGE_LENGTH);
        return;
    }

    callResult = Fl_ExitTransfer(&nrc);

    if(callResult == FL_REJECTED)
    {
        Uds_SendNegative(request[0U], nrc);
    }
    else
    {
        uint8 response[1U];
        response[0U] = UDS_SERVICE_REQUEST_TRANSFER_EXIT + 0x40U;
        Uds_SendRsp(response, 1U);
    }
}

static uint32 Fl_GetU32Be(const uint8* data)
{
    return ((uint32)data[0U] << 24U) | ((uint32)data[1U] << 16U) |
           ((uint32)data[2U] << 8U) | (uint32)data[3U];
}

static void Fl_PutU32Be(uint8* data, uint32 value)
{
    data[0U] = (uint8)(value >> 24U);
    data[1U] = (uint8)(value >> 16U);
    data[2U] = (uint8)(value >> 8U);
    data[3U] = (uint8)value;
}

/*31 FF03 response record (after "71 01 FF 03", 11 bytes):
  [0] slot A metadata valid (0/1)
  [1] slot B metadata valid (0/1)
  [2..5] slot A buildTime, big-endian (0xFFFFFFFF when invalid/untrusted)
  [6..9] slot B buildTime, big-endian (0xFFFFFFFF when invalid/untrusted)
  [10] suggested download target slot (0 = A, 1 = B; Fl_TargetSlot rule)
Metadata reads are plain memory reads - no driver, no job, synchronous.*/
static void Fl_ReadSlotStatus(uint8* out)
{
    boolean validA = AppSlots_MetaValid(APP_SLOT_A);
    boolean validB = AppSlots_MetaValid(APP_SLOT_B);

    out[0U] = ((validA == TRUE) ? 1U : 0U);
    out[1U] = ((validB == TRUE) ? 1U : 0U);
    Fl_PutU32Be(&out[2U], ((validA == TRUE) ?
                           AppSlots_Meta(APP_SLOT_A)->buildTime : 0xFFFFFFFFUL));
    Fl_PutU32Be(&out[6U], ((validB == TRUE) ?
                           AppSlots_Meta(APP_SLOT_B)->buildTime : 0xFFFFFFFFUL));
    out[10U] = Fl_TargetSlot();
}

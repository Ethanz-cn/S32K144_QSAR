/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_fl.c
 * Description: Flash-download state machine tests (Fl module, Boot role):
 *              erase ledger enforcement, App transfer with the
 *              phrase-alignment carry buffer, block counter rejection,
 *              chunked CRC verification (0x0202) and the whole-image
 *              dependency check (0xFF01), plus the RAM flash driver flow:
 *              34/36/37 download into the emulated driver area (no flash
 *              backend involved), 0x0202 checksum and 0xFF02 start with
 *              header/CRC validation and the backend handover. Flash
 *              content is emulated in a RAM array (default 0xFF like
 *              erased PFlash), the driver area in a second array the
 *              FLASH_DRIVER_BASE redirect points at; flash backends are
 *              stub API tables bound through the same Fl_BindDriver
 *              indirection the target uses.
 *-----------------------------------------------------------------------------
 */

#include "test_framework.h"
#include "Fl.h"
#include "Uds.h"
#include "CanTp.h"
#include "Manual_CanIf.h"
#include "Can.h"
#include "Mcu.h"
#include "Crc32.h"
#include "AppImageInfo.h"
#include "FlashDriverInfo.h"
#include "FlsDrv_Api.h"
#include "test_globals.h"
#include <string.h>

#define EMUL_SIZE  ((uint32)(APP_IMAGE_END - APP_IMAGE_BASE))
#define SECTOR     0x1000U
#define IMG_INFO_OFF ((uint32)(APP_IMAGE_INFO_ADDR_PHYS - APP_IMAGE_BASE))

/*the fake driver image the RAM-flow cases download: header + content,
sized above FLASH_DRIVER_MIN_IMAGE so the download request accepts it*/
#define FAKE_DRV_SIZE  (FLASH_DRIVER_MIN_IMAGE + 64U)

/*---- emulated flash (App region), erased default ----*/
static uint8 gFlashEmul[EMUL_SIZE];

/*---- controllable flash backend stubs ----*/
static Std_ReturnType stub_init(void);
static Std_ReturnType stub_erase(uint32 addr, uint32 len);
static Std_ReturnType stub_write(uint32 addr, const uint8* src, uint32 len);
static void stub_main(void);
static FlsDrv_JobResultType stub_get(void);
static void stub_cancel(void);

static Std_ReturnType gEraseRet;
static Std_ReturnType gWriteRet;
static Std_ReturnType gReadRet;
static FlsDrv_JobResultType gJobResult;
static int gPumpsUntilOk;    /*getJobResult stays PENDING this many pumps*/
static int gCancelCalls;

static Std_ReturnType stub_init(void)
{
    return E_OK;
}

static Std_ReturnType stub_erase(uint32 addr, uint32 len)
{
    (void)addr;
    (void)len;
    return gEraseRet;
}

static Std_ReturnType stub_write(uint32 addr, const uint8* src, uint32 len)
{
    if(((addr - APP_IMAGE_BASE) < EMUL_SIZE) &&
       ((addr - APP_IMAGE_BASE + len) <= EMUL_SIZE))
    {
        memcpy(&gFlashEmul[addr - APP_IMAGE_BASE], src, len);
    }
    return gWriteRet;
}

static Std_ReturnType stub_read(uint32 addr, uint8* dst, uint32 len)
{
    if(((addr - APP_IMAGE_BASE) < EMUL_SIZE) &&
       ((addr - APP_IMAGE_BASE + len) <= EMUL_SIZE))
    {
        memcpy(dst, &gFlashEmul[addr - APP_IMAGE_BASE], len);
    }
    return gReadRet;
}

static void stub_main(void)
{
}

static FlsDrv_JobResultType stub_get(void)
{
    if(gPumpsUntilOk > 0)
    {
        gPumpsUntilOk--;
        return FLSDRV_JOB_PENDING;
    }
    return gJobResult;
}

static void stub_cancel(void)
{
    gCancelCalls++;
}

/*the stub backend table - bound through Fl_BindDriver exactly the way the
target binds a backend (host tests bind upfront, the firmware binds via
0xFF02 Fl_StartDriver)*/
static const FlsDrv_ApiType gStubApi =
{
    stub_init,
    stub_erase,
    stub_write,
    stub_read,
    stub_main,
    stub_get,
    stub_cancel
};

/*---- second backend (the "downloaded driver"): bound through 0xFF02 ----*/
static int gStub2EraseCalls;
static int gStub2CancelCalls;

static Std_ReturnType stub2_init(void);
static Std_ReturnType stub2_erase(uint32 addr, uint32 len);
static Std_ReturnType stub2_write(uint32 addr, const uint8* src, uint32 len);
static Std_ReturnType stub2_read(uint32 addr, uint8* dst, uint32 len);
static void stub2_main(void);
static FlsDrv_JobResultType stub2_get(void);
static void stub2_cancel(void);

static Std_ReturnType stub2_init(void)
{
    return E_OK;
}

static Std_ReturnType stub2_erase(uint32 addr, uint32 len)
{
    (void)addr;
    (void)len;
    gStub2EraseCalls++;
    return E_OK;
}

static Std_ReturnType stub2_write(uint32 addr, const uint8* src, uint32 len)
{
    (void)addr;
    (void)src;
    (void)len;
    return E_OK;
}

static Std_ReturnType stub2_read(uint32 addr, uint8* dst, uint32 len)
{
    (void)addr;
    memset(dst, 0x55U, (size_t)len);
    return E_OK;
}

static void stub2_main(void)
{
}

static FlsDrv_JobResultType stub2_get(void)
{
    return FLSDRV_JOB_OK;
}

static void stub2_cancel(void)
{
    gStub2CancelCalls++;
}

static const FlsDrv_ApiType gStub2Api =
{
    stub2_init,
    stub2_erase,
    stub2_write,
    stub2_read,
    stub2_main,
    stub2_get,
    stub2_cancel
};

/*---- helpers ----*/

static void fl_setup(boolean withDriver)
{
    Uds_Init(UDS_ROLE_BOOT, UDS_SESSION_PROGRAMMING);
    if(withDriver == TRUE)
    {
        Fl_BindDriver(&gStubApi);
    }
    else
    {
        Fl_BindDriver(NULL_PTR);
    }
    Fl_InitSession();
    memset(gFlashEmul, 0xFF, sizeof(gFlashEmul));
    memset(g_testFlashDriver, 0xFF, FLASH_DRIVER_AREA_SIZE);
    gReadRet = E_OK;
    gEraseRet = E_OK;
    gWriteRet = E_OK;
    gJobResult = FLSDRV_JOB_OK;
    gPumpsUntilOk = 0;
    gCancelCalls = 0;
    gStub2EraseCalls = 0;
    gStub2CancelCalls = 0;
    CanStub_TxReset();
    McuStub_ResetClear();
}

/*pump the Fl job machine AND the Uds/CanTp cadence: the final response is
queued by Fl but only hits the Can capture when CanTp_MainFunction runs,
and every frame on the bus needs its TX-done confirmation before CanTp is
free for the next response (the CAN ISR does this in the firmware). P3
stays frozen while a job is pending, so even the 400-pass dependency pump
cannot time out*/
static void fl_pump(int maxPasses)
{
    int i;
    for(i = 0; i < maxPasses; i++)
    {
        Fl_MainFunction();
        Uds_MainFunction();
        CanStub_TxConfirmPending();
    }
}

/*erase + download + exit a full sector of 0xA5s (the standard fixture the
CRC/dependency cases build on)*/
static void download_a5_sector(void)
{
    static uint8 block[SECTOR];
    uint8 nrc = 0U;

    memset(block, 0xA5U, sizeof(block));
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_ACCEPTED);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_TransferData(0x01U, block, 64U, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_TransferData(0x02U, block, SECTOR - 64U, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);
}

/*---- cases ----*/

static void test_erase_without_driver_rejected(void)
{
    uint8 nrc = 0U;

    fl_setup(FALSE);
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT);
}

static void test_erase_job_reports_pass(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x00U, 0U, 0U, 0U}), 6U);
}

static void test_app_download_requires_erased_ledger(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    /*no erase yet: the App download is refused with 0x70*/
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_UPLOAD_DOWNLOAD_NOT_ACCEPTED);

    /*after the erase the exact range is accepted*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_ACCEPTED);
}

static void test_app_transfer_with_carry_and_crc_fail(void)
{
    uint8 nrc = 0U;
    /*4096 = 1001+1001+1001+1001+92: four blocks hold back a 1..4 byte
    phrase tail, the last block drains it - exercises the carry shifts*/
    static const uint16 blockLen[5] = {1001U, 1001U, 1001U, 1001U, 92U};
    uint8 block[1100U];
    uint8 expected[SECTOR];
    uint32 expectedCrc;
    uint32 i;

    fl_setup(TRUE);

    /*erase sector 0*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);

    /*download exactly the erased span, odd-sized blocks*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_ACCEPTED);
    for(i = 0U; i < 5U; i++)
    {
        uint16 j;
        for(j = 0U; j < blockLen[i]; j++)
        {
            block[j] = (uint8)(i * 7U + j);
        }
        /*every block carries a phrase-aligned multiple (1000/1000/1000/1000/96
        after the 1..4 byte carry), so each one starts a driver write job*/
        TF_ASSERT_EQ(Fl_TransferData((uint8)(i + 1U), block, blockLen[i], &nrc),
                     FL_JOB_STARTED);
        fl_pump(10);   /*write job -> 76 <counter>*/
    }
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);   /*carry already drained*/

    /*flash content: the assembled stream, 4 held-back bytes shifted in order*/
    for(i = 0U; i < SECTOR; i++)
    {
        uint32 blockIdx = 0U;
        uint32 off = (uint32)i;
        while(off >= 1001U) { off -= 1001U; blockIdx++; }
        expected[i] = (uint8)(blockIdx * 7U + off);
    }
    TF_ASSERT_MEM(gFlashEmul, expected, SECTOR);

    /*checkMemory FAIL with a wrong CRC (result record 0x01). One check per
    download: the state machine closes the cycle back to IDLE afterwards,
    so the PASS variant is exercised in the dependency test, which runs
    its own checkMemory first*/
    expectedCrc = Crc32_Calc(gFlashEmul, SECTOR);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_CheckMemory(APP_IMAGE_BASE, SECTOR, expectedCrc ^ 0xFFFFFFFFU, &nrc),
                 FL_JOB_STARTED);
    fl_pump(30);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0x02U, 0x02U, 0x01U, 0U, 0U}), 6U);
}

static void test_wrong_block_counter_scraps_download(void)
{
    uint8 nrc = 0U;
    uint8 payload[16U];

    fl_setup(TRUE);
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_ACCEPTED);

    /*counter 0x02 while 0x01 is expected: 0x73 and the download resets*/
    TF_ASSERT_EQ(Fl_TransferData(0x02U, payload, 8U, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);
    /*back to IDLE: a fresh 34 for the same erased range works again*/
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_ACCEPTED);
}

static void test_dependency_routine_validates_metadata_and_image(void)
{
    uint8 nrc = 0U;
    AppImageInfoType meta;
    uint32 imageCrc;

    fl_setup(TRUE);
    download_a5_sector();
    /*checkMemory PASS marks the segment checksum-valid (also asserts the
    positive response here, the carry test covers the FAIL branch)*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_CheckMemory(APP_IMAGE_BASE, SECTOR,
                                Crc32_Calc(gFlashEmul, SECTOR), &nrc), FL_JOB_STARTED);
    fl_pump(30);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0x02U, 0x02U, 0x00U, 0U, 0U}), 6U);

    /*metadata block must carry the CRC of [BASE, INFO): the rest of the
    region is erased 0xFF, so the value is deterministic*/
    imageCrc = Crc32_Calc(gFlashEmul, IMG_INFO_OFF);
    meta.magic = APP_IMAGE_MAGIC;
    meta.version = APP_IMAGE_VERSION;
    meta.imageEnd = APP_IMAGE_INFO_ADDR_PHYS;
    meta.crc32 = imageCrc;
    memset(meta.reserved, 0, sizeof(meta.reserved));
    memcpy(g_testAppImageInfo, &meta, sizeof(meta));   /*DepPump reads the block through the redirected pointer*/

    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(400);   /*442336 bytes in 2048-byte chunks*/
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x01U, 0U, 0U, 0U}), 6U);
}

static void test_cancel_running_job_resets_session(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    gPumpsUntilOk = 3;   /*erase now takes a few passes: job is running*/
    Fl_MainFunction();
    TF_ASSERT_EQ(gCancelCalls, 0);

    /*a cancel (what Uds does when a new request interrupts the job)*/
    Fl_CancelJob();
    TF_ASSERT_EQ(gCancelCalls, 1);
    /*the ledger is scrapped: an App download is refused until re-erase*/
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_IMAGE_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_UPLOAD_DOWNLOAD_NOT_ACCEPTED);
}

/*---- RAM flash driver flow (Common/FlashDriverInfo.h) ----*/

/*content byte at image offset i is (uint8)(i*3) - the download cases
transfer exactly this pattern so the pre-built header CRC stays valid*/
static uint8 drv_pattern_byte(uint32 imageOffset)
{
    return (uint8)(imageOffset * 3U);
}

/*lay out a complete fake downloaded image in the emulated driver area:
header (CRC over the content) + api ref pointing at the second stub table
+ 0x5A-free content pattern. Returns the CRC the header carries.*/
static uint32 build_fake_driver(void)
{
    FlashDriver_ApiRefType ref;
    FlashDriverInfoType info;
    uint32 crc;
    uint32 i;

    memset(g_testFlashDriver, 0xFF, FLASH_DRIVER_AREA_SIZE);
    for(i = FLASH_DRIVER_INFO_SIZE; i < FAKE_DRV_SIZE; i++)
    {
        ((uint8*)g_testFlashDriver)[i] = drv_pattern_byte(i);
    }
    ref.api = &gStub2Api;
    memcpy(&((uint8*)g_testFlashDriver)[FLASH_DRIVER_APIREF_OFFSET], &ref, sizeof(ref));
    crc = Crc32_Calc(&((const uint8*)g_testFlashDriver)[FLASH_DRIVER_INFO_SIZE],
                     (FAKE_DRV_SIZE - FLASH_DRIVER_INFO_SIZE));
    info.magic = FLASH_DRIVER_MAGIC;
    info.version = FLASH_DRIVER_VERSION;
    info.reserved0 = 0U;
    info.crc32 = crc;
    info.imageSize = FAKE_DRV_SIZE;
    memset(info.reserved, 0, sizeof(info.reserved));
    memcpy(g_testFlashDriver, &info, sizeof(info));
    return crc;
}

/*download the fake driver image over the RAM path (34/36/37). The 0x36
stream is the whole tester-side image file starting at image offset 0
(header + api ref + content), byte-exact what build_fake_driver laid
into the emulated area, so the header CRC keeps matching*/
static void download_fake_driver(void)
{
    uint8 block[FAKE_DRV_SIZE];
    uint8 nrc = 0U;
    uint32 i;

    memcpy(block, g_testFlashDriver,
           (size_t)(FLASH_DRIVER_INFO_SIZE + sizeof(FlashDriver_ApiRefType)));
    for(i = (FLASH_DRIVER_INFO_SIZE + sizeof(FlashDriver_ApiRefType)); i < FAKE_DRV_SIZE; i++)
    {
        block[i] = drv_pattern_byte(i);
    }
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, &nrc), FL_ACCEPTED);
    /*one block (<= 4095): RAM path answers 76 right away, no job*/
    TF_ASSERT_EQ(Fl_TransferData(0x01U, block, (uint16)FAKE_DRV_SIZE, &nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);
}

static void test_driver_download_needs_no_backend(void)
{
    uint8 nrc = 0U;
    uint8 payload[FAKE_DRV_SIZE];
    uint8 expected[8U];
    uint32 i;

    fl_setup(FALSE);
    build_fake_driver();

    /*an undersized image is refused outright*/
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, 16U, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);

    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, &nrc), FL_ACCEPTED);
    /*wrong counter on the RAM path scraps the download like on flash*/
    TF_ASSERT_EQ(Fl_TransferData(0x02U, payload, 8U, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, &nrc), FL_ACCEPTED);

    /*the tester-side stream: header block first, then the content pattern
    (the api ref bytes ride inside the stream like in the real .bin)*/
    memcpy(payload, g_testFlashDriver, FLASH_DRIVER_INFO_SIZE);
    for(i = FLASH_DRIVER_INFO_SIZE; i < FAKE_DRV_SIZE; i++)
    {
        payload[i] = drv_pattern_byte(i);
    }
    TF_ASSERT_EQ(Fl_TransferData(0x01U, payload, 32U, &nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_TransferData(0x02U, &payload[32U], (uint16)(FAKE_DRV_SIZE - 32U), &nrc),
                 FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);

    /*content landed byte-exact behind the header (first 8 checked
    explicitly, the rest via the 0x0202 case below)*/
    for(i = 0U; i < 8U; i++)
    {
        expected[i] = drv_pattern_byte(FLASH_DRIVER_INFO_SIZE + i);
    }
    TF_ASSERT_MEM(&((const uint8*)g_testFlashDriver)[FLASH_DRIVER_INFO_SIZE], expected, 8U);
}

static void test_driver_checksum_and_start_binds_backend(void)
{
    uint8 nrc = 0U;
    const uint8 startReq[4U] = {0x31U, 0x01U, 0xFFU, 0x02U};
    uint32 crc;

    fl_setup(FALSE);
    (void)build_fake_driver();
    CanStub_TxReset();

    /*0xFF02 before any download: NRC 0x24 on the bus*/
    Fl_ProcessRoutineControl(startReq, 4U);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x24U, 0U, 0U, 0U, 0U}), 4U);

    download_fake_driver();

    /*RAM 0x0202: chunked job over the emulated driver area, PASS record.
    Like on the App path, the checksum covers the WHOLE downloaded range
    [BASE, BASE+received) - header included. (The header's own crc32 field
    is the separate content-only check 0xFF02 relies on.)*/
    crc = Crc32_Calc((const uint8*)g_testFlashDriver, FAKE_DRV_SIZE);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_CheckMemory(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, crc, &nrc), FL_JOB_STARTED);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0x02U, 0x02U, 0x00U, 0U, 0U}), 6U);

    /*0xFF02: header valid, CRC matches -> the second backend is bound and
    the positive 71 01 FF02 00 goes out*/
    CanStub_TxReset();
    Fl_ProcessRoutineControl(startReq, 4U);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x02U, 0x00U, 0U, 0U}), 6U);

    /*erase now runs through the downloaded "driver" (stub2), not stub1*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(gStub2EraseCalls, 1);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x00U, 0U, 0U, 0U}), 6U);

    /*an armed session refuses a second 0xFF02 (and a driver re-download)*/
    CanStub_TxReset();
    Fl_ProcessRoutineControl(startReq, 4U);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x24U, 0U, 0U, 0U, 0U}), 4U);
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR);
}

static void test_driver_start_rejects_corrupted_image(void)
{
    uint8 nrc = 0U;
    const uint8 startReq[4U] = {0x31U, 0x01U, 0xFFU, 0x02U};

    fl_setup(FALSE);
    (void)build_fake_driver();
    download_fake_driver();

    /*flip one content byte: the header CRC no longer matches*/
    ((uint8*)g_testFlashDriver)[FLASH_DRIVER_INFO_SIZE] ^= 0xFFU;
    CanStub_TxReset();
    Fl_ProcessRoutineControl(startReq, 4U);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x72U, 0U, 0U, 0U, 0U}), 4U);
    /*still unbound: erase stays refused with NRC 0x22*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_IMAGE_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT);
}

static void test_driver_start_rejects_size_mismatch(void)
{
    uint8 nrc = 0U;
    uint8 block[FAKE_DRV_SIZE];
    const uint8 startReq[4U] = {0x31U, 0x01U, 0xFFU, 0x02U};
    uint32 i;

    fl_setup(FALSE);
    (void)build_fake_driver();

    /*download 8 bytes MORE than the patched header imageSize says: the
    segment closes complete (328 == declared), but 0xFF02 sees
    received(328) != imageSize(320) -> NRC 0x72*/
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE + 8U, &nrc), FL_ACCEPTED);
    memcpy(block, g_testFlashDriver, (size_t)FAKE_DRV_SIZE);
    TF_ASSERT_EQ(Fl_TransferData(0x01U, block, (uint16)FAKE_DRV_SIZE, &nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_TransferData(0x02U, block, 8U, &nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);

    CanStub_TxReset();
    Fl_ProcessRoutineControl(startReq, 4U);
    fl_pump(5);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x72U, 0U, 0U, 0U, 0U}), 4U);
}

static void test_driver_download_refused_when_armed(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);   /*bound + armed (host shortcut for a started driver)*/
    TF_ASSERT_EQ(Fl_DownloadRequest(FLASH_DRIVER_BASE, FAKE_DRV_SIZE, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_SEQUENCE_ERROR);
}

/*the 0x34 wire length gate: 34 44 addr(4) size(4) = exactly 10 bytes. This is
the bus-level entry the host suite never exercised (all download cases call
Fl_DownloadRequest directly) - the first real board flagged it with NRC 0x13.
Address-independent by design: the host build redirects FLASH_DRIVER_BASE
into process memory, so a wire 0x1FFF8800 cannot resolve here - a length-pass
10-byte request is followed one layer deeper via the format byte (0x31).*/
static void test_request_download_wire_length(void)
{
    uint8 req[11U];
    uint32 i;

    fl_setup(FALSE);
    for(i = 0U; i < 11U; i++) { req[i] = 0U; }
    req[0U] = 0x34U;
    req[1U] = 0x44U;

    /*9 and 11 bytes: rejected with NRC 0x13, session stays clean*/
    CanStub_TxReset();
    Fl_ProcessRequestDownload(req, 11U);
    fl_pump(2);   /*responses leave on the next CanTp/Uds mainfunction tick*/
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x34U, 0x13U, 0U, 0U, 0U, 0U}), 4U);
    Fl_ProcessRequestDownload(req, 9U);
    fl_pump(2);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x34U, 0x13U, 0U, 0U, 0U, 0U}), 4U);

    /*exactly 10 bytes pass the length gate; a wrong format byte then trips
    the next layer (0x31), proving the request walked past the length check*/
    req[1U] = 0x45U;
    CanStub_TxReset();
    Fl_ProcessRequestDownload(req, 10U);
    fl_pump(2);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x34U, 0x31U, 0U, 0U, 0U, 0U}), 4U);
}

static const tf_case gCases[] =
{
    {"fl/erase without bound driver -> NRC 0x22", test_erase_without_driver_rejected},
    {"fl/erase job reports PASS", test_erase_job_reports_pass},
    {"fl/app download requires exact erased ledger entry", test_app_download_requires_erased_ledger},
    {"fl/app transfer carry buffer + checkMemory fail", test_app_transfer_with_carry_and_crc_fail},
    {"fl/wrong block counter scraps the download", test_wrong_block_counter_scraps_download},
    {"fl/dependency routine validates metadata + image", test_dependency_routine_validates_metadata_and_image},
    {"fl/cancel running job scraps session", test_cancel_running_job_resets_session},
    {"fl/driver download needs no flash backend", test_driver_download_needs_no_backend},
    {"fl/driver checksum + start binds the downloaded backend", test_driver_checksum_and_start_binds_backend},
    {"fl/driver start rejects corrupted image", test_driver_start_rejects_corrupted_image},
    {"fl/driver start rejects size mismatch", test_driver_start_rejects_size_mismatch},
    {"fl/driver download refused once armed", test_driver_download_refused_when_armed},
    {"fl/0x34 wire length gate (9/11B -> NRC 0x13)", test_request_download_wire_length},
};

int run_fl_tests(void)
{
    TF_RUN(gCases);
    return TF_SUMMARY();
}

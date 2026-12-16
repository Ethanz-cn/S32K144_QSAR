/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_fl.c
 * Description: Flash-download state machine tests (Fl module, Boot role):
 *              A/B slot erase rules (one slot per erase, anti-brick
 *              refusal of the only valid slot), the 31 FF03 slot status
 *              report and the download-target rule, erase ledger
 *              enforcement, App transfer with the phrase-alignment carry
 *              buffer, block counter rejection, chunked CRC verification
 *              (0x0202) and the whole-image dependency check (0xFF01)
 *              that commits the activation journal record, plus the RAM
 *              flash driver flow: 34/36/37 download into the emulated
 *              driver area (no flash backend involved), 0x0202 checksum
 *              and 0xFF02 start with header/CRC validation and the
 *              backend handover. Flash content is emulated in a RAM array
 *              spanning both slots at the physical addresses (default
 *              0xFF like erased PFlash), slot metadata blocks and the
 *              status sector live in the process-memory stores the
 *              AppSlots.h redirects point at (tests/stubs/test_globals.h);
 *              flash backends are stub API tables bound through the same
 *              Fl_BindDriver indirection the target uses.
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
#include "AppSlots.h"
#include "FlashDriverInfo.h"
#include "FlsDrv_Api.h"
#include "test_globals.h"
#include <string.h>

/*emulated flash spans BOTH slots at the physical addresses
  [APP_SLOT_A_BASE, APP_SLOT_B_END) - the status sector and the Fls test
  area sit outside and are handled through their own backing stores*/
#define EMUL_SIZE  ((uint32)(APP_SLOT_B_END - APP_SLOT_A_BASE))
#define SECTOR     0x1000U
/*slot A metadata offset inside the emulated flash (CRC range end marker)*/
#define IMG_INFO_OFF_A ((uint32)(APP_SLOT_A_INFO_ADDR_PHYS - APP_SLOT_A_BASE))
#define IMG_INFO_OFF_B ((uint32)(APP_SLOT_B_INFO_ADDR_PHYS - APP_SLOT_A_BASE))
#define SLOT_SPAN   ((uint32)(APP_SLOT_A_END - APP_SLOT_A_BASE))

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
static int gEraseCalls;      /*all erase invocations (slot + status sector)*/

static Std_ReturnType stub_init(void)
{
    return E_OK;
}

static Std_ReturnType stub_erase(uint32 addr, uint32 len)
{
    gEraseCalls++;
    if((addr == (uint32)APP_STATUS_SECTOR_ADDR) &&
       (len == APP_STATUS_SECTOR_SIZE))
    {
        /*the journal full-sector erase ("write-full then erase",
        Fl_JournalStart): blank the emulated sector like the hardware*/
        memset(g_testStatusSector, 0xFF, APP_STATUS_SECTOR_SIZE);
    }
    return gEraseRet;
}

static Std_ReturnType stub_write(uint32 addr, const uint8* src, uint32 len)
{
    if(((uint32)addr >= (uint32)APP_STATUS_SECTOR_ADDR) &&
       (((uint32)addr + len) <= ((uint32)APP_STATUS_SECTOR_ADDR + APP_STATUS_SECTOR_SIZE)))
    {
        /*the activation journal write (0xFF01 commit) lands in its own
        backing store - on the host APP_STATUS_SECTOR_ADDR redirects there,
        so Fl passes exactly this address to the driver*/
        memcpy((void*)((uint8*)APP_STATUS_SECTOR_ADDR + ((uint32)addr - (uint32)APP_STATUS_SECTOR_ADDR)),
               src, len);
    }
    else if(((addr - APP_SLOT_A_BASE) < EMUL_SIZE) &&
            ((addr - APP_SLOT_A_BASE + len) <= EMUL_SIZE))
    {
        memcpy(&gFlashEmul[addr - APP_SLOT_A_BASE], src, len);
    }
    else
    {
        /*outside both: silently ignored like the old behavior*/
    }
    return gWriteRet;
}

static Std_ReturnType stub_read(uint32 addr, uint8* dst, uint32 len)
{
    if(((addr - APP_SLOT_A_BASE) < EMUL_SIZE) &&
       ((addr - APP_SLOT_A_BASE + len) <= EMUL_SIZE))
    {
        memcpy(dst, &gFlashEmul[addr - APP_SLOT_A_BASE], len);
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

/*install a fully valid v2 metadata block for a slot (magic/version/
imageEnd/metaCrc - what patch_crc.py would have patched): the block lands
in the redirected process-memory store AppSlots_Meta reads. Returns the
whole-image CRC the block carries for the erased region behind base
([slotBase, slotInfo) all 0xFF) so tests can program matching images. The
same 32 bytes are also laid into the emulated flash at the slot tail like
the real download would (the 0x0202 span checksum covers them).*/
static uint32 install_slot_meta(uint8 slot, uint32 buildTime)
{
    AppImageInfoType meta;
    uint32 imageCrc;
    uint32 infoOff = ((slot == APP_SLOT_B) ? IMG_INFO_OFF_B : IMG_INFO_OFF_A);
    uint32 base = gAppSlots[slot].base;

    /*CRC range of THIS slot: [slotBase, slotInfo) within the emulated flash*/
    imageCrc = Crc32_Calc(&gFlashEmul[base - APP_SLOT_A_BASE],
                          (uint32)(AppSlots_MetaPhys(slot) - base));
    meta.magic = APP_IMAGE_MAGIC;
    meta.version = APP_IMAGE_VERSION;
    meta.imageEnd = AppSlots_MetaPhys(slot);
    meta.crc32 = imageCrc;
    meta.buildTime = buildTime;
    meta.metaCrc = Crc32_Calc((const uint8*)&meta, APP_IMAGE_META_CRC_LEN);
    memset(meta.reserved, 0, sizeof(meta.reserved));
    memcpy(g_testSlotInfo[slot], &meta, sizeof(meta));   /*AppSlots_Meta reads here*/
    memcpy(&gFlashEmul[infoOff], &meta, sizeof(meta));   /*flash view of the tail*/
    return imageCrc;
}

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
    memset(g_testSlotInfo, 0xFF, sizeof(g_testSlotInfo));       /*factory: no metadata*/
    memset(g_testStatusSector, 0xFF, sizeof(g_testStatusSector)); /*empty journal*/
    memset(g_testFlashDriver, 0xFF, FLASH_DRIVER_AREA_SIZE);
    gReadRet = E_OK;
    gEraseRet = E_OK;
    gWriteRet = E_OK;
    gJobResult = FLSDRV_JOB_OK;
    gPumpsUntilOk = 0;
    gCancelCalls = 0;
    gEraseCalls = 0;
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_ACCEPTED);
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT);
}

static void test_erase_job_reports_pass(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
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
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_UPLOAD_DOWNLOAD_NOT_ACCEPTED);

    /*after the erase the exact range is accepted*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_ACCEPTED);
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);

    /*download exactly the erased span, odd-sized blocks*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_ACCEPTED);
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
    TF_ASSERT_EQ(Fl_CheckMemory(APP_SLOT_A_BASE, SECTOR, expectedCrc ^ 0xFFFFFFFFU, &nrc),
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_ACCEPTED);

    /*counter 0x02 while 0x01 is expected: 0x73 and the download resets*/
    TF_ASSERT_EQ(Fl_TransferData(0x02U, payload, 8U, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_WRONG_BLOCK_SEQUENCE_COUNTER);
    /*back to IDLE: a fresh 34 for the same erased range works again*/
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_ACCEPTED);
}

static void test_dependency_routine_validates_metadata_and_image(void)
{
    uint8 nrc = 0U;
    const AppStatusRecordType* rec = (const AppStatusRecordType*)APP_STATUS_SECTOR_ADDR;
    AppSlots_JournalType journal;
    AppImageInfoType brokenMeta;
    uint32 imageCrc;

    fl_setup(TRUE);
    download_a5_sector();
    /*checkMemory PASS marks the segment checksum-valid (also asserts the
    positive response here, the carry test covers the FAIL branch)*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_CheckMemory(APP_SLOT_A_BASE, SECTOR,
                                Crc32_Calc(gFlashEmul, SECTOR), &nrc), FL_JOB_STARTED);
    fl_pump(30);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0x02U, 0x02U, 0x00U, 0U, 0U}), 6U);

    /*a metadata block that fails AppSlots_MetaValid (what the Boot will
    demand at reset) must FAIL the dependency check: corrupt the metaCrc of
    an otherwise valid v2 block*/
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);
    memcpy(&brokenMeta, g_testSlotInfo[APP_SLOT_A], sizeof(brokenMeta));
    brokenMeta.metaCrc ^= 0x1U;
    memcpy(g_testSlotInfo[APP_SLOT_A], &brokenMeta, sizeof(brokenMeta));
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(20);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x01U, 0x01U, 0U, 0U}), 6U);

    /*restore the valid block: FF01 hashes [BASE, INFO) against its CRC -
    the rest of the slot is erased 0xFF, so the value is deterministic -
    then COMMITS the activation: the journal record lands through the
    driver write (captured in the status-sector backing store) BEFORE the
    PASS response goes out*/
    imageCrc = install_slot_meta(APP_SLOT_A, 1797159768U);
    (void)imageCrc;
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(400);   /*220128 CRC bytes in 2048-byte chunks + the record write*/
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x01U, 0x00U, 0U, 0U}), 6U);
    TF_ASSERT_EQ(AppSlots_RecordValid(rec), TRUE);
    TF_ASSERT_EQ(rec->active, (uint32)APP_SLOT_A);
    AppSlots_JournalRead(&journal);
    TF_ASSERT_TRUE(journal.hasActive);
    TF_ASSERT_EQ(journal.active, APP_SLOT_A);
    TF_ASSERT_EQ(journal.appendIndex, 1U);
}

/*full journal: 0xFF01 erases the status sector first ("write-full then
erase"), the commit record lands at slot 0 of the fresh sector*/
static void test_dependency_erases_full_journal_before_commit(void)
{
    uint8 nrc = 0U;
    const AppStatusRecordType* rec = (const AppStatusRecordType*)APP_STATUS_SECTOR_ADDR;
    AppStatusRecordType filler;
    uint16 i;

    fl_setup(TRUE);
    download_a5_sector();
    TF_ASSERT_EQ(Fl_CheckMemory(APP_SLOT_A_BASE, SECTOR,
                                Crc32_Calc(gFlashEmul, SECTOR), &nrc), FL_JOB_STARTED);
    fl_pump(30);
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);

    /*fill every record slot with a VALID record: no append position left*/
    for(i = 0U; i < APP_STATUS_REC_COUNT; i++)
    {
        AppSlots_RecordBuild(&filler, APP_SLOT_B);
        memcpy(&((uint8*)APP_STATUS_SECTOR_ADDR)[(uint32)i * APP_STATUS_REC_SIZE],
               &filler, APP_STATUS_REC_SIZE);
    }

    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(400);   /*CRC pump + status-sector erase + record write*/
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x01U, 0x00U, 0U, 0U}), 6U);
    /*the stub erase blanked the emulated sector, the record went to slot 0*/
    TF_ASSERT_EQ(AppSlots_RecordValid(rec), TRUE);
    TF_ASSERT_EQ(rec->active, (uint32)APP_SLOT_A);
    TF_ASSERT_EQ(AppSlots_RecordErased(rec + 1U), TRUE);
}

/*the second slot download appends BEHIND the first record: last-valid wins*/
static void test_dependency_appends_second_slot_record(void)
{
    uint8 nrc = 0U;
    uint8 block[SECTOR];
    const AppStatusRecordType* recs = (const AppStatusRecordType*)APP_STATUS_SECTOR_ADDR;
    AppSlots_JournalType journal;

    fl_setup(TRUE);
    /*slot A first (fixture reused): erase, download, checksum, commit*/
    download_a5_sector();
    TF_ASSERT_EQ(Fl_CheckMemory(APP_SLOT_A_BASE, SECTOR,
                                Crc32_Calc(gFlashEmul, SECTOR), &nrc), FL_JOB_STARTED);
    fl_pump(30);
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(400);
    TF_ASSERT_EQ(recs[0U].active, (uint32)APP_SLOT_A);

    /*slot B next session: fresh erase ledger, same content, commit*/
    memset(block, 0x5AU, sizeof(block));
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_B_BASE, SECTOR, &nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_TransferData(0x01U, block, 64U, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_TransferData(0x02U, block, SECTOR - 64U, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_ExitTransfer(&nrc), FL_ACCEPTED);
    TF_ASSERT_EQ(Fl_CheckMemory(APP_SLOT_B_BASE, SECTOR,
                                Crc32_Calc(&gFlashEmul[APP_SLOT_B_BASE - APP_SLOT_A_BASE],
                                           SECTOR), &nrc), FL_JOB_STARTED);
    fl_pump(30);
    (void)install_slot_meta(APP_SLOT_B, 1797159768U);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_DependencyRoutine(&nrc), FL_JOB_STARTED);
    fl_pump(400);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x05U, 0x71U, 0x01U, 0xFFU, 0x01U, 0x00U, 0U, 0U}), 6U);

    /*two records, newest (slot B) wins*/
    TF_ASSERT_EQ(AppSlots_RecordValid(&recs[0U]), TRUE);
    TF_ASSERT_EQ(recs[0U].active, (uint32)APP_SLOT_A);
    TF_ASSERT_EQ(AppSlots_RecordValid(&recs[1U]), TRUE);
    TF_ASSERT_EQ(recs[1U].active, (uint32)APP_SLOT_B);
    AppSlots_JournalRead(&journal);
    TF_ASSERT_EQ(journal.active, APP_SLOT_B);
    TF_ASSERT_EQ(journal.appendIndex, 2U);
}

static void test_cancel_running_job_resets_session(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    gPumpsUntilOk = 3;   /*erase now takes a few passes: job is running*/
    Fl_MainFunction();
    TF_ASSERT_EQ(gCancelCalls, 0);

    /*a cancel (what Uds does when a new request interrupts the job)*/
    Fl_CancelJob();
    TF_ASSERT_EQ(gCancelCalls, 1);
    /*the ledger is scrapped: an App download is refused until re-erase*/
    TF_ASSERT_EQ(Fl_DownloadRequest(APP_SLOT_A_BASE, SECTOR, &nrc), FL_REJECTED);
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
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
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_REJECTED);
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

/*---- A/B slot rules (Common/AppSlots.h): erase ranges, anti-brick, ----*/
/*---- 31 FF03 status report and the download target rule             ----*/

/*only ONE slot per erase: cross-slot spans, the Fls test area and the
status sector answer NRC 0x31; a plain slot-B range is accepted*/
static void test_erase_range_is_slot_wise(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);

    /*span across both slots (one sector each): out of range*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_END - SECTOR, 2U * SECTOR, &nrc),
                 FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);

    /*Fls test area (below the status sector): not a slot*/
    TF_ASSERT_EQ(Fl_EraseRoutine(0x0007C000UL, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);

    /*the activation status sector: never erasable over the wire*/
    TF_ASSERT_EQ(Fl_EraseRoutine((uint32)APP_STATUS_SECTOR_ADDR, APP_STATUS_SECTOR_SIZE, &nrc),
                 FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);

    /*unaligned/odd lengths keep the old rejection*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE + 4U, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_REQUEST_OUT_OF_RANGE);

    /*slot B ranges work like slot A always did: one sector and the full
    54-sector span of slot B*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE, SLOT_SPAN, &nrc), FL_JOB_STARTED);
    fl_pump(10);
}

/*anti-brick: the ONLY metadata-valid slot cannot be erased (NRC 0x22),
any other range stays allowed; with both slots valid both are erasable*/
static void test_antibrick_refuses_erasing_the_only_valid_slot(void)
{
    uint8 nrc = 0U;

    fl_setup(TRUE);
    /*factory-blank board: everything erasable*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);

    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);   /*only A valid*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT);
    /*even a one-sector range inside A is refused*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_END - SECTOR, SECTOR, &nrc), FL_REJECTED);
    TF_ASSERT_EQ(nrc, UDS_NEG_RESPONSE_CONDITIONS_NOT_CORRECT);
    /*B (the invalid slot) erases freely - that is the recovery path*/
    CanStub_TxReset();
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE, SLOT_SPAN, &nrc), FL_JOB_STARTED);
    fl_pump(10);

    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);   /*both valid now*/
    (void)install_slot_meta(APP_SLOT_B, 1797159767U);
    /*either slot may be erased when a rollback copy exists*/
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_A_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
    TF_ASSERT_EQ(Fl_EraseRoutine(APP_SLOT_B_BASE, SECTOR, &nrc), FL_JOB_STARTED);
    fl_pump(10);
}

/*the download-target rule (Fl_TargetSlot, served by 31 FF03): invalid slot
first, otherwise the non-active slot, older build without a journal*/
static void test_target_slot_rule(void)
{
    AppStatusRecordType rec;

    fl_setup(TRUE);
    /*both blank -> A (factory start)*/
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_A);

    /*only B valid -> A is the invalid one*/
    (void)install_slot_meta(APP_SLOT_B, 1797159768U);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_A);

    /*only A valid -> B*/
    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 1797159768U);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_B);

    /*both valid, no journal -> the OLDER build is the target (the newer
    image keeps guarding the rollback); tie -> A*/
    (void)install_slot_meta(APP_SLOT_B, 1797159767U);   /*B older*/
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_B);
    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 1797159767U);   /*A older (tie->A not hit)*/
    (void)install_slot_meta(APP_SLOT_B, 1797159768U);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_A);
    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 42U);           /*exact tie -> A*/
    (void)install_slot_meta(APP_SLOT_B, 42U);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_A);

    /*both valid + journal active=B -> target A, and vice versa*/
    fl_setup(TRUE);
    (void)install_slot_meta(APP_SLOT_A, 1797159767U);
    (void)install_slot_meta(APP_SLOT_B, 1797159768U);
    AppSlots_RecordBuild(&rec, APP_SLOT_B);
    memcpy((void*)APP_STATUS_SECTOR_ADDR, &rec, APP_STATUS_REC_SIZE);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_A);
    AppSlots_RecordBuild(&rec, APP_SLOT_A);
    memcpy((void*)APP_STATUS_SECTOR_ADDR, &rec, APP_STATUS_REC_SIZE);
    TF_ASSERT_EQ(Fl_TargetSlot(), APP_SLOT_B);
}

/*inject a tester flow-control CTS the way the CAN ISR would (the 15-byte
FF03 record needs FF + 2 CFs: CanTp waits for this between them)*/
static void inject_fc_cts(void)
{
    Can_HwType  mb;
    PduInfoType pdu;
    uint8       fc[8U] = {0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

    mb.CanId = CAN_TP_RX_CAN_ID;
    pdu.SduDataPtr = fc;
    pdu.SduLength = 8U;
    CanIf_RxIndication(&mb, &pdu);
    Uds_MainFunction();
}

/*31 01 FF 03 over the wire: "71 01 FF 03" + [validA validB timeA(4,BE)
timeB(4,BE) target]; invalid slots report 0xFFFFFFFF buildTime; works
without a bound flash driver (pure metadata reads). The 15-byte record
rides as FF + CF1 + CF2 through CanTp (FC injected per the DID test
pattern in test_uds.c).*/
static void test_ff03_slot_status_report(void)
{
    /*blank board: single-frame 71 01 FF 03 00 00 <FF x4> <FF x4> 00 ...,
    SF carries only 6 of the 15 bytes -> still multi-frame, FC needed*/
    fl_setup(FALSE);
    CanStub_TxReset();
    Fl_ProcessRoutineControl(((const uint8[]){0x31U, 0x01U, 0xFFU, 0x03U}), 4U);
    fl_pump(3);                       /*FF flushed + confirmed*/
    inject_fc_cts();
    fl_pump(3);                       /*CF1 + CF2 out*/
    TF_ASSERT_EQ(CanStub_TxCaptured(), 3);
    /*FF: 0x10 0x0F, payload head 71 01 FF 03 + validA=0 validB=0*/
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x10U, 0x0FU, 0x71U, 0x01U, 0xFFU, 0x03U, 0x00U, 0x00U}), 8U);
    /*CF1 (SN=1): buildTime A = 0xFFFFFFFF (invalid), buildTime B head FF FF FF*/
    TF_ASSERT_MEM(CanStub_TxFrame(1),
                  ((const uint8[]){0x21U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU}), 8U);
    /*CF2 (SN=2): buildTime B tail FF, target = A (both blank -> A), padding
    after the payload is 0x00 (the CanTp writer pads with 0xFF or 0x00 - the
    first 2 bytes are contract, so only they are asserted strictly)*/
    TF_ASSERT_EQ(CanStub_TxFrame(2)[0U], 0x22U);
    TF_ASSERT_EQ(CanStub_TxFrame(2)[1U], 0xFFU);
    TF_ASSERT_EQ(CanStub_TxFrame(2)[2U], APP_SLOT_A);

    /*A valid (buildTime 0x12345678), B invalid: target B*/
    fl_setup(FALSE);
    (void)install_slot_meta(APP_SLOT_A, 0x12345678U);
    CanStub_TxReset();
    Fl_ProcessRoutineControl(((const uint8[]){0x31U, 0x01U, 0xFFU, 0x03U}), 4U);
    fl_pump(3);
    inject_fc_cts();
    fl_pump(3);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 3);
    /*FF: 71 01 FF 03, validA=1 validB=0*/
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x10U, 0x0FU, 0x71U, 0x01U, 0xFFU, 0x03U, 0x01U, 0x00U}), 8U);
    /*CF1: buildTime A big-endian, then B's FF FF FF*/
    TF_ASSERT_MEM(CanStub_TxFrame(1),
                  ((const uint8[]){0x21U, 0x12U, 0x34U, 0x56U, 0x78U, 0xFFU, 0xFFU, 0xFFU}), 8U);
    /*CF2: buildTime B last byte FF + target B*/
    TF_ASSERT_EQ(CanStub_TxFrame(2)[0U], 0x22U);
    TF_ASSERT_EQ(CanStub_TxFrame(2)[1U], 0xFFU);
    TF_ASSERT_EQ(CanStub_TxFrame(2)[2U], APP_SLOT_B);
}

/*wrong lengths / subfunctions on the new routine*/
static void test_ff03_rejects_bad_requests(void)
{
    fl_setup(FALSE);

    /*5 bytes with options: NRC 0x13*/
    CanStub_TxReset();
    Fl_ProcessRoutineControl(((const uint8[]){0x31U, 0x01U, 0xFFU, 0x03U, 0x00U}), 5U);
    fl_pump(5);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x13U, 0U, 0U, 0U, 0U}), 4U);

    /*unknown routine id: NRC 0x31 (out of range), the FF03 stays exclusive*/
    CanStub_TxReset();
    Fl_ProcessRoutineControl(((const uint8[]){0x31U, 0x01U, 0xFFU, 0x04U}), 4U);
    fl_pump(5);
    TF_ASSERT_MEM(CanStub_TxFrame(0),
                  ((const uint8[]){0x03U, 0x7FU, 0x31U, 0x31U, 0U, 0U, 0U, 0U}), 4U);
}

static const tf_case gCases[] =
{
    {"fl/erase without bound driver -> NRC 0x22", test_erase_without_driver_rejected},
    {"fl/erase job reports PASS", test_erase_job_reports_pass},
    {"fl/erase range is slot-wise (no cross-slot/status/test area)", test_erase_range_is_slot_wise},
    {"fl/anti-brick refuses erasing the only valid slot", test_antibrick_refuses_erasing_the_only_valid_slot},
    {"fl/target slot rule (invalid/non-active/older)", test_target_slot_rule},
    {"fl/31 FF03 slot status report", test_ff03_slot_status_report},
    {"fl/31 FF03 rejects bad requests", test_ff03_rejects_bad_requests},
    {"fl/app download requires exact erased ledger entry", test_app_download_requires_erased_ledger},
    {"fl/app transfer carry buffer + checkMemory fail", test_app_transfer_with_carry_and_crc_fail},
    {"fl/wrong block counter scraps the download", test_wrong_block_counter_scraps_download},
    {"fl/dependency routine validates metadata + image", test_dependency_routine_validates_metadata_and_image},
    {"fl/dependency erases full journal before commit", test_dependency_erases_full_journal_before_commit},
    {"fl/dependency appends second slot record", test_dependency_appends_second_slot_record},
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

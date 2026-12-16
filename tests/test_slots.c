/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_slots.c
 * Description: Dual-slot A/B helpers (Common/AppSlots.c): the activation
 *              journal parser (last valid record wins, torn records are
 *              skipped, append position = first fully-erased slot, full
 *              sector detection), the per-slot metadata validity gate
 *              (magic/version/imageEnd/metaCrc) and the slot address
 *              routing. Metadata blocks and the status sector live in the
 *              process-memory stores the AppSlots.h redirects point at
 *              (tests/stubs/test_globals.h); no flash emulation needed -
 *              AppSlots reads them as plain memory.
 *-----------------------------------------------------------------------------
 */

#include "test_framework.h"
#include "AppSlots.h"
#include "AppImageInfo.h"
#include "Crc32.h"
#include "test_globals.h"
#include <string.h>

static void slots_setup(void)
{
    memset(g_testSlotInfo, 0xFF, sizeof(g_testSlotInfo));
    memset(g_testStatusSector, 0xFF, sizeof(g_testStatusSector));
}

/*write a fully valid v2 metadata block into a slot's redirected store*/
static void put_meta(uint8 slot, uint32 buildTime)
{
    AppImageInfoType meta;

    meta.magic = APP_IMAGE_MAGIC;
    meta.version = APP_IMAGE_VERSION;
    meta.imageEnd = AppSlots_MetaPhys(slot);
    meta.crc32 = 0x11223344UL;   /*arbitrary - meta validity ignores it*/
    meta.buildTime = buildTime;
    meta.metaCrc = Crc32_Calc((const uint8*)&meta, APP_IMAGE_META_CRC_LEN);
    memset(meta.reserved, 0, sizeof(meta.reserved));
    memcpy(g_testSlotInfo[slot], &meta, sizeof(meta));
}

/*append a journal record at record index i (build + place in the store)*/
static void put_record(uint16 i, uint8 active)
{
    AppStatusRecordType rec;

    AppSlots_RecordBuild(&rec, active);
    memcpy((uint8*)APP_STATUS_SECTOR_ADDR + ((uint32)i * APP_STATUS_REC_SIZE),
           &rec, APP_STATUS_REC_SIZE);
}

/*---- record helpers ----*/

static void test_record_build_is_valid_and_erased_checks(void)
{
    AppStatusRecordType rec;
    uint8 raw[APP_STATUS_REC_SIZE];

    slots_setup();
    AppSlots_RecordBuild(&rec, APP_SLOT_B);
    TF_ASSERT_EQ(rec.magic, (uint32)APP_STATUS_REC_MAGIC);
    TF_ASSERT_EQ(rec.active, (uint32)APP_SLOT_B);
    TF_ASSERT_EQ(rec.reserved, 0xFFFFFFFFUL);
    TF_ASSERT_EQ(rec.crc, Crc32_Calc((const uint8*)&rec, APP_STATUS_REC_CRC_LEN));
    TF_ASSERT_EQ(AppSlots_RecordValid(&rec), TRUE);
    TF_ASSERT_EQ(AppSlots_RecordErased(&rec), FALSE);

    /*flipping any byte of the CRC input invalidates the record*/
    rec.active = APP_SLOT_A;
    TF_ASSERT_EQ(AppSlots_RecordValid(&rec), FALSE);

    memset(raw, 0xFF, sizeof(raw));
    TF_ASSERT_EQ(AppSlots_RecordErased((const AppStatusRecordType*)raw), TRUE);
    raw[3] = 0x00U;   /*a torn phrase tail: not erased, not valid*/
    TF_ASSERT_EQ(AppSlots_RecordErased((const AppStatusRecordType*)raw), FALSE);
    TF_ASSERT_EQ(AppSlots_RecordValid((const AppStatusRecordType*)raw), FALSE);
}

/*---- journal scan (Common/AppSlots.h: last VALID record wins) ----*/

static void test_journal_empty_sector_has_no_active(void)
{
    AppSlots_JournalType j;

    slots_setup();
    AppSlots_JournalRead(&j);
    TF_ASSERT_EQ(j.hasActive, FALSE);
    TF_ASSERT_EQ(j.active, APP_SLOT_NONE);
    TF_ASSERT_EQ(j.appendIndex, 0U);   /*fresh sector appends at slot 0*/
}

static void test_journal_last_valid_record_wins(void)
{
    AppSlots_JournalType j;

    slots_setup();
    put_record(0U, APP_SLOT_A);
    put_record(1U, APP_SLOT_B);
    put_record(2U, APP_SLOT_A);
    AppSlots_JournalRead(&j);
    TF_ASSERT_EQ(j.hasActive, TRUE);
    TF_ASSERT_EQ(j.active, APP_SLOT_A);
    TF_ASSERT_EQ(j.appendIndex, 3U);
}

static void test_journal_torn_and_garbage_records_are_skipped(void)
{
    AppSlots_JournalType j;
    uint8* sector = (uint8*)APP_STATUS_SECTOR_ADDR;

    slots_setup();
    put_record(0U, APP_SLOT_A);
    /*record 1: torn write (magic phrase landed, CRC phrase erased) - the
    exact power-cut shape a 16-byte two-phrase record can produce*/
    memset(&sector[1U * APP_STATUS_REC_SIZE], 0,
           APP_STATUS_REC_CRC_LEN);                          /*phrase 1: garbage*/
    memset(&sector[1U * APP_STATUS_REC_SIZE + APP_STATUS_REC_OFF_CRC],
           0xFF, APP_STATUS_REC_SIZE - APP_STATUS_REC_OFF_CRC);  /*phrase 2: erased*/
    /*record 2: CRC deliberately broken (bit flip in stored crc)*/
    put_record(2U, APP_SLOT_B);
    ((AppStatusRecordType*)(uintptr_t)&sector[2U * APP_STATUS_REC_SIZE])->crc ^= 0x80U;
    /*record 3: active slot out of range*/
    put_record(3U, 2U);
    /*record 4: valid, must win over everything before it*/
    put_record(4U, APP_SLOT_B);

    AppSlots_JournalRead(&j);
    TF_ASSERT_EQ(j.hasActive, TRUE);
    TF_ASSERT_EQ(j.active, APP_SLOT_B);
    TF_ASSERT_EQ(j.appendIndex, 5U);
}

static void test_journal_full_sector_reports_no_append_slot(void)
{
    AppSlots_JournalType j;
    uint16 i;

    slots_setup();
    for(i = 0U; i < APP_STATUS_REC_COUNT; i++)
    {
        put_record(i, ((i & 1U) != 0U) ? APP_SLOT_B : APP_SLOT_A);
    }
    AppSlots_JournalRead(&j);
    TF_ASSERT_EQ(j.appendIndex, APP_STATUS_REC_COUNT);   /*full -> erase next*/
    TF_ASSERT_EQ(j.active, APP_SLOT_B);   /*last record (index 255, odd) is B*/
}

static void test_journal_append_index_is_first_erased_slot(void)
{
    AppSlots_JournalType j;
    uint8* sector = (uint8*)APP_STATUS_SECTOR_ADDR;

    slots_setup();
    put_record(0U, APP_SLOT_A);
    put_record(1U, APP_SLOT_B);
    /*record 2 left erased, record 3 carries data (the hole shape after a
    torn write followed by an append at the next slot): the append position
    is still the FIRST erased slot (2), while the active record is the last
    valid one (1) - records behind a hole cannot be newer in practice, and
    the parser keeps the deterministic first-erased rule*/
    put_record(3U, APP_SLOT_B);
    AppSlots_JournalRead(&j);
    TF_ASSERT_EQ(j.active, APP_SLOT_B);
    TF_ASSERT_EQ(j.appendIndex, 2U);
    (void)sector;
}

/*---- metadata validity gate ----*/

static void test_meta_valid_accepts_well_formed_block(void)
{
    slots_setup();
    put_meta(APP_SLOT_A, 1797159768U);
    put_meta(APP_SLOT_B, 1797159767U);
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), TRUE);
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_B), TRUE);
    TF_ASSERT_EQ(AppSlots_Meta(APP_SLOT_A)->buildTime, 1797159768UL);
    TF_ASSERT_EQ(AppSlots_Meta(APP_SLOT_B)->buildTime, 1797159767UL);
    /*erased store (0xFF): magic mismatch -> invalid, no crash*/
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), TRUE);   /*recheck after B install*/
}

static void test_meta_valid_rejects_damaged_blocks(void)
{
    AppImageInfoType meta;

    slots_setup();
    put_meta(APP_SLOT_A, 42U);
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), TRUE);

    /*wrong magic*/
    memcpy(&meta, g_testSlotInfo[APP_SLOT_A], sizeof(meta));
    meta.magic = 0x12345678UL;
    memcpy(g_testSlotInfo[APP_SLOT_A], &meta, sizeof(meta));
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), FALSE);

    /*wrong version (a v1 image must not validate on the v2 contract)*/
    put_meta(APP_SLOT_A, 42U);
    memcpy(&meta, g_testSlotInfo[APP_SLOT_A], sizeof(meta));
    meta.version = 1U;
    meta.metaCrc = Crc32_Calc((const uint8*)&meta, APP_IMAGE_META_CRC_LEN);
    memcpy(g_testSlotInfo[APP_SLOT_A], &meta, sizeof(meta));
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), FALSE);

    /*imageEnd from the other slot (cross-flashed info block)*/
    put_meta(APP_SLOT_A, 42U);
    memcpy(&meta, g_testSlotInfo[APP_SLOT_A], sizeof(meta));
    meta.imageEnd = AppSlots_MetaPhys(APP_SLOT_B);
    memcpy(g_testSlotInfo[APP_SLOT_A], &meta, sizeof(meta));
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), FALSE);

    /*metaCrc not covering a patched buildTime (stale patch)*/
    put_meta(APP_SLOT_A, 42U);
    memcpy(&meta, g_testSlotInfo[APP_SLOT_A], sizeof(meta));
    meta.buildTime = 43U;   /*metaCrc now stale*/
    memcpy(g_testSlotInfo[APP_SLOT_A], &meta, sizeof(meta));
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), FALSE);

    /*erased block*/
    slots_setup();
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_A), FALSE);
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_B), FALSE);

    /*out-of-range slot is rejected, not dereferenced*/
    TF_ASSERT_EQ(AppSlots_MetaValid(2U), FALSE);
    TF_ASSERT_EQ(AppSlots_MetaValid(APP_SLOT_NONE), FALSE);
}

/*---- slot address routing ----*/

static void test_of_addr_routes_both_slots(void)
{
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_SLOT_A_BASE), APP_SLOT_A);
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_SLOT_A_END - 1U), APP_SLOT_A);
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_SLOT_B_BASE), APP_SLOT_B);
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_SLOT_B_END - 1U), APP_SLOT_B);
    /*the slot boundary belongs to B*/
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_SLOT_A_END), APP_SLOT_B);
    /*boot region, Fls test area, status sector, far flash: no slot*/
    TF_ASSERT_EQ(AppSlots_OfAddr(0x0U), APP_SLOT_NONE);
    TF_ASSERT_EQ(AppSlots_OfAddr(0x0007C000UL), APP_SLOT_NONE);
    TF_ASSERT_EQ(AppSlots_OfAddr(APP_STATUS_SECTOR_ADDR_PHYS), APP_SLOT_NONE);
    TF_ASSERT_EQ(AppSlots_OfAddr(0xFFFFFFFFUL), APP_SLOT_NONE);
}

static void test_geometry_table_matches_the_header_constants(void)
{
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_A].base, 0x00010000UL);
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_A].end, 0x00046000UL);
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_B].base, 0x00046000UL);
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_B].end, 0x0007C000UL);
    TF_ASSERT_EQ(AppSlots_MetaPhys(APP_SLOT_A), 0x00045FE0UL);
    TF_ASSERT_EQ(AppSlots_MetaPhys(APP_SLOT_B), 0x0007BFE0UL);
    /*the info block is the last 32 bytes of its slot*/
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_A].end - AppSlots_MetaPhys(APP_SLOT_A),
                 APP_IMAGE_INFO_SIZE);
    TF_ASSERT_EQ(gAppSlots[APP_SLOT_B].end - AppSlots_MetaPhys(APP_SLOT_B),
                 APP_IMAGE_INFO_SIZE);
}

static const tf_case gCases[] =
{
    {"slots/record build is valid, erased check exact", test_record_build_is_valid_and_erased_checks},
    {"slots/journal empty sector has no active", test_journal_empty_sector_has_no_active},
    {"slots/journal last valid record wins", test_journal_last_valid_record_wins},
    {"slots/journal torn/garbage records are skipped", test_journal_torn_and_garbage_records_are_skipped},
    {"slots/journal full sector reports no append slot", test_journal_full_sector_reports_no_append_slot},
    {"slots/journal append index is first erased slot", test_journal_append_index_is_first_erased_slot},
    {"slots/meta validity accepts well-formed blocks", test_meta_valid_accepts_well_formed_block},
    {"slots/meta validity rejects damaged blocks", test_meta_valid_rejects_damaged_blocks},
    {"slots/OfAddr routes both slots and the gaps", test_of_addr_routes_both_slots},
    {"slots/geometry table matches the header constants", test_geometry_table_matches_the_header_constants},
};

int run_slots_tests(void)
{
    TF_RUN(gCases);
    return TF_SUMMARY();
}

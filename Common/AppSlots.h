/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: AppSlots.h
 * Author: Ethan_z
 * CreateDate: 2026-12-16
 * Description: Dual-slot A/B App memory contract, shared by the Boot reset
 *              decision (Boot/src/boot.c), the flashing services
 *              (Boot/src/Fl.c) and the post-build patcher
 *              (cmake/scripts/patch_crc.py mirrors the constants below -
 *              update both together). PFlash layout (4KB sectors x128):
 *              Boot 0x00000-0x0FFFF, slot A 0x10000-0x45FFF (54 sectors,
 *              info block at the slot tail), slot B 0x46000-0x7BFFF (54
 *              sectors), Fls test/parameter area 0x7C000-0x7EFFF (12KB,
 *              via Fls only), activation status sector 0x7F000 (journal).
 *              Every image owns a complete flash picture of one slot:
 *              vector table at the slot base, AppImageInfo at the slot tail.
 *
 *              The info/status addresses carry #ifndef guards so the host
 *              test suite can redirect them into process memory (see
 *              tests/stubs/test_globals.h); the *_PHYS twins are the
 *              firmware's physical constants and never redirect.
 *-----------------------------------------------------------------------------
 */

#ifndef APP_SLOTS_H
#define APP_SLOTS_H

#include "typedefs.h"
#include "AppImageInfo.h"

/*slot indices (journal records, 31 FF03 response, handshake param0)*/
#define APP_SLOT_COUNT   (2U)
#define APP_SLOT_A       (0U)
#define APP_SLOT_B       (1U)
#define APP_SLOT_NONE    (0xFFU)

/*Slot A: PFlash sectors 16..69 (54 x 4KB), info block at the slot tail*/
#ifndef APP_SLOT_A_BASE
#define APP_SLOT_A_BASE         (0x00010000UL)
#endif
#define APP_SLOT_A_END          (0x00046000UL)   /*exclusive: 0x10000 + 54*4KB*/
#ifndef APP_SLOT_A_INFO_ADDR
#define APP_SLOT_A_INFO_ADDR    (0x00045FE0UL)   /*= APP_SLOT_A_END - 32*/
#endif
#define APP_SLOT_A_INFO_ADDR_PHYS (0x00045FE0UL)

/*Slot B: PFlash sectors 70..123 (54 x 4KB), info block at the slot tail*/
#ifndef APP_SLOT_B_BASE
#define APP_SLOT_B_BASE         (0x00046000UL)
#endif
#define APP_SLOT_B_END          (0x0007C000UL)   /*exclusive*/
#ifndef APP_SLOT_B_INFO_ADDR
#define APP_SLOT_B_INFO_ADDR    (0x0007BFE0UL)   /*= APP_SLOT_B_END - 32*/
#endif
#define APP_SLOT_B_INFO_ADDR_PHYS (0x0007BFE0UL)

/*activation status sector (last PFlash sector, 4KB): append-only journal,
one 16-byte record per activation. Power-safe: the LAST record that passes
magic+CRC validation wins; the sector is erased whole only when full (worst
case after a power cut there is the buildTime fallback instead of a record).
Never touched on the reset path - reads only. Fls test/parameter area sits
at 0x7C000..0x7EFFF right below it (sector 124..126, Fls access only).*/
#ifndef APP_STATUS_SECTOR_ADDR
#define APP_STATUS_SECTOR_ADDR     (0x0007F000UL)
#endif
#define APP_STATUS_SECTOR_ADDR_PHYS (0x0007F000UL)
#define APP_STATUS_SECTOR_SIZE     (0x1000UL)

/*journal record: fixed 16 bytes = one 8-byte phrase pair, so a torn write
(phrase 2 missing after a power cut) can only fail the CRC, never activate
a half-record. crc covers the first 8 bytes (magic + active).*/
#define APP_STATUS_REC_MAGIC     (0x4C4E524AUL)  /*"JRNL", little-endian word*/
#define APP_STATUS_REC_SIZE      (16U)
#define APP_STATUS_REC_CRC_LEN   (8U)            /*magic + active*/
#define APP_STATUS_REC_OFF_CRC   (8U)
#define APP_STATUS_REC_COUNT     (APP_STATUS_SECTOR_SIZE / APP_STATUS_REC_SIZE)

typedef struct
{
    uint32 magic;     /*APP_STATUS_REC_MAGIC*/
    uint32 active;    /*slot index of the activated image (< APP_SLOT_COUNT)*/
    uint32 crc;       /*CRC-32 over the first 8 bytes of this record*/
    uint32 reserved;  /*kept erased (0xFFFFFFFF) so a record is 2 clean phrases*/
} AppStatusRecordType;

_Static_assert(sizeof(AppStatusRecordType) == APP_STATUS_REC_SIZE,
               "AppStatusRecordType must stay 16 bytes (check typedefs.h uint32)");

/*slot geometry (physical constants, host-test safe - only the info/status
ADDRESSES redirect into process memory, never the base/end range values)*/
typedef struct
{
    uint32 base;   /*inclusive: vector table address at reset*/
    uint32 end;    /*exclusive: first byte behind the info block*/
} AppSlotType;

extern const AppSlotType gAppSlots[APP_SLOT_COUNT];

/*metadata block of a slot - reads the (redirectable) info address, so on the
host it lands in process memory and on the target in memory-mapped flash*/
const AppImageInfoType* AppSlots_Meta(uint8 slot);

/*physical info address of a slot (the imageEnd sanity value patch_crc
writes - independent of any host redirection)*/
uint32 AppSlots_MetaPhys(uint8 slot);

/*full metadata validity: magic + version + imageEnd (== physical info addr)
+ metaCrc over the first 20 bytes. Does NOT hash the image body - the
whole-image CRC runs separately at jump time (Boot) / at 0xFF01 (Fl).*/
boolean AppSlots_MetaValid(uint8 slot);

/*slot containing addr, or APP_SLOT_NONE (status sector and Fls test area
are NOT slots)*/
uint8 AppSlots_OfAddr(uint32 addr);

/*build a valid journal record (magic + active + record CRC + erased pad)*/
void AppSlots_RecordBuild(AppStatusRecordType* rec, uint8 active);

/*record is fully erased (all 0xFF - append position)*/
boolean AppSlots_RecordErased(const AppStatusRecordType* rec);

/*record is trustworthy: magic sane, active sane, record CRC matches*/
boolean AppSlots_RecordValid(const AppStatusRecordType* rec);

/*scan the whole status sector (read-only, no flash driver needed): last
valid record wins as the active slot; the append position is the first
fully-erased record slot (== APP_STATUS_REC_COUNT when the sector is full).
Torn/garbage records are skipped - later valid records still count, because
a torn write can only happen at the append position, never behind it.*/
typedef struct
{
    boolean hasActive;    /*at least one valid record found*/
    uint8   active;       /*slot index of the last valid record*/
    uint16  appendIndex;  /*first fully-erased record slot; COUNT = full*/
} AppSlots_JournalType;

void AppSlots_JournalRead(AppSlots_JournalType* out);

#endif /* APP_SLOTS_H */

/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: AppSlots.c
 * Author: Ethan_z
 * CreateDate: 2026-12-16
 * Description: Dual-slot A/B helpers (Common/AppSlots.h): slot geometry
 *              table, per-slot metadata validation and the read-only
 *              journal parser for the activation status sector. Pure logic
 *              over memory-mapped flash - no MCAL, no flash driver, so it
 *              is host-testable (tests/test_slots.c) and shared by the
 *              Boot reset path and the flashing services.
 *-----------------------------------------------------------------------------
 */

#include "AppSlots.h"
#include "Crc32.h"

/*physical geometry (Common/AppSlots.h): base/end are physical constants on
every build, the info/status ADDRESSES redirect into process memory on the
host (tests/stubs/test_globals.h)*/
const AppSlotType gAppSlots[APP_SLOT_COUNT] =
{
    { APP_SLOT_A_BASE, APP_SLOT_A_END },   /*slot A: 0x10000..0x45FFF*/
    { APP_SLOT_B_BASE, APP_SLOT_B_END }    /*slot B: 0x46000..0x7BFFF*/
};

const AppImageInfoType* AppSlots_Meta(uint8 slot)
{
    if(slot == APP_SLOT_A)
    {
        return (const AppImageInfoType*)APP_SLOT_A_INFO_ADDR;
    }
    if(slot == APP_SLOT_B)
    {
        return (const AppImageInfoType*)APP_SLOT_B_INFO_ADDR;
    }
    return NULL_PTR;
}

uint32 AppSlots_MetaPhys(uint8 slot)
{
    return ((slot == APP_SLOT_A) ? APP_SLOT_A_INFO_ADDR_PHYS :
            ((slot == APP_SLOT_B) ? APP_SLOT_B_INFO_ADDR_PHYS : 0UL));
}

boolean AppSlots_MetaValid(uint8 slot)
{
    const AppImageInfoType* meta = AppSlots_Meta(slot);
    uint32 metaCrc;

    if(slot >= APP_SLOT_COUNT)
    {
        return FALSE;
    }
    if((meta->magic != APP_IMAGE_MAGIC) ||
       (meta->version != APP_IMAGE_VERSION) ||
       (meta->imageEnd != AppSlots_MetaPhys(slot)))
    {
        return FALSE;
    }
    /*metaCrc protects the block itself (magic..buildTime): patch_crc writes
    it LAST, after imageEnd/crc32/buildTime landed, so a damaged or torn
    info block cannot validate*/
    metaCrc = Crc32_Calc((const uint8*)meta, APP_IMAGE_META_CRC_LEN);
    return (boolean)((metaCrc == meta->metaCrc) ? TRUE : FALSE);
}

uint8 AppSlots_OfAddr(uint32 addr)
{
    if((addr >= gAppSlots[APP_SLOT_A].base) && (addr < gAppSlots[APP_SLOT_A].end))
    {
        return APP_SLOT_A;
    }
    if((addr >= gAppSlots[APP_SLOT_B].base) && (addr < gAppSlots[APP_SLOT_B].end))
    {
        return APP_SLOT_B;
    }
    return APP_SLOT_NONE;
}

void AppSlots_RecordBuild(AppStatusRecordType* rec, uint8 active)
{
    rec->magic = APP_STATUS_REC_MAGIC;
    rec->active = (uint32)active;
    rec->reserved = 0xFFFFFFFFUL;   /*erased pattern: phrase writes 1->0 only*/
    rec->crc = Crc32_Calc((const uint8*)rec, APP_STATUS_REC_CRC_LEN);
}

boolean AppSlots_RecordErased(const AppStatusRecordType* rec)
{
    const uint8* raw = (const uint8*)rec;
    uint32 i;

    for(i = 0U; i < APP_STATUS_REC_SIZE; i++)
    {
        if(raw[i] != 0xFFU)
        {
            return FALSE;
        }
    }
    return TRUE;
}

boolean AppSlots_RecordValid(const AppStatusRecordType* rec)
{
    uint32 crc;

    if((rec->magic != APP_STATUS_REC_MAGIC) ||
       (rec->active >= (uint32)APP_SLOT_COUNT))
    {
        return FALSE;
    }
    crc = Crc32_Calc((const uint8*)rec, APP_STATUS_REC_CRC_LEN);
    return (boolean)((crc == rec->crc) ? TRUE : FALSE);
}

void AppSlots_JournalRead(AppSlots_JournalType* out)
{
    const uint8* sector = (const uint8*)APP_STATUS_SECTOR_ADDR;
    uint16 i;

    out->hasActive = FALSE;
    out->active = APP_SLOT_NONE;
    out->appendIndex = APP_STATUS_REC_COUNT;

    /*scan every record slot: a torn write can only sit at the former append
    position, so the last valid record of the whole sector is always the
    newest activation (never shadowed by older data)*/
    for(i = 0U; i < APP_STATUS_REC_COUNT; i++)
    {
        const AppStatusRecordType* rec =
            (const AppStatusRecordType*)(sector + ((uint32)i * APP_STATUS_REC_SIZE));

        if(AppSlots_RecordErased(rec) == TRUE)
        {
            if(out->appendIndex == APP_STATUS_REC_COUNT)
            {
                out->appendIndex = i;   /*first erased slot = append position*/
            }
        }
        else if(AppSlots_RecordValid(rec) == TRUE)
        {
            out->hasActive = TRUE;
            out->active = (uint8)rec->active;
        }
        else
        {
            /*torn or garbage record: skip, keep scanning*/
        }
    }
}

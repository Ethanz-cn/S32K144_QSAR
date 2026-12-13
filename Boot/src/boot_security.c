/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot_security.c
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: Boot-side Security Access (27) algorithm, levels 03/04 with a
 *              4-byte seed. Seeds mix an LCG with the Gpt 5ms tick so two
 *              entries into flash mode rarely repeat a seed. Generic 27
 *              machinery + the flashing gate it feeds live in Uds.c.
 *-----------------------------------------------------------------------------
 */

#include "boot_security.h"
#include "Uds.h"
#include "boot_mcal.h"

#define SEC32_KEY_XOR_MASK   0x9E3779B9UL

static uint32 gSecLcgState = 0x7654321UL;

/*key = rotateLeft7(seed) ^ mask, 32-bit big-endian on the wire*/
static uint32 Sec32_Derive(uint32 seed)
{
    return ((seed << 7U) | (seed >> 25U)) ^ SEC32_KEY_XOR_MASK;
}

static void Sec32_GetSeed(uint8* seed, uint8 len)
{
    uint32 value;
    uint8 i;

    gSecLcgState = (gSecLcgState * 1664525UL) + 1013904223UL;
    value = gSecLcgState ^ gBootTick5ms ^ (gBootTick5ms << 17U);
    if(value == 0UL)
    {
        value = 1UL;
    }

    for(i = 0U; i < len; i++)
    {
        seed[i] = (uint8)(value >> (uint32)(24U - (uint32)(i * 8U)));
    }
}

static boolean Sec32_VerifyKey(const uint8* seed, const uint8* key, uint8 len)
{
    uint32 seedValue = 0UL;
    uint32 keyValue = 0UL;
    uint8 i;

    for(i = 0U; i < len; i++)
    {
        seedValue = (seedValue << 8U) | seed[i];
        keyValue = (keyValue << 8U) | key[i];
    }

    return (Sec32_Derive(seedValue) == keyValue) ? TRUE : FALSE;
}

static const Uds_SecurityConfigType gSecConfig =
{
    0x03U,                  /*requestSeedLevel*/
    0x04U,                  /*sendKeyLevel*/
    4U,                     /*seedLength, key length follows*/
    Sec32_GetSeed,
    Sec32_VerifyKey
};

void BootSec_Init(void)
{
    Uds_SetSecurityConfig(&gSecConfig);
}

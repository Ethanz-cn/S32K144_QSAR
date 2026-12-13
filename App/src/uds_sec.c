/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: uds_sec.c
 * Author: Ethan_z
 * CreateDate: 2026-12-13
 * Description: App-side Security Access (27) algorithm, levels 01/02 with a
 *              2-byte seed. Seeds mix an LCG with the free-running 1ms
 *              task counter so two power-cycles rarely repeat a seed.
 *              Generic 27 machinery + the gates it feeds live in Uds.c.
 *-----------------------------------------------------------------------------
 */

#include "uds_sec.h"
#include "Uds.h"

/*1ms task counter (App/src/app_task.c), the only entropy source needed at
this level: a diagnostic tester requests seeds seconds apart, one LCG step
plus the tick difference is plenty for a demo*/
extern volatile uint32_t g_1ms_cnt;

#define SEC16_KEY_XOR_MASK   0x5A17U

static uint32 gSecLcgState = 0x1234567U;

/*key = rotateLeft3(seed) ^ mask, 16-bit big-endian on the wire*/
static uint16 Sec16_Derive(uint16 seed)
{
    return (uint16)(((uint16)(seed << 3U) | (uint16)(seed >> 13U)) ^ SEC16_KEY_XOR_MASK);
}

static void Sec16_GetSeed(uint8* seed, uint8 len)
{
    uint16 value;

    gSecLcgState = (gSecLcgState * 1664525UL) + 1013904223UL;
    value = (uint16)(((gSecLcgState >> 16U) & 0xFFFFU) ^
                     (uint16)g_1ms_cnt ^ (uint16)(g_1ms_cnt >> 16U));
    if(value == 0U)
    {
        value = 1U;
    }

    seed[0U] = (uint8)(value >> 8U);
    seed[1U] = (uint8)(value & 0xFFU);
    /*only ever configured with the 2-byte seed length*/
    (void)len;
}

static boolean Sec16_VerifyKey(const uint8* seed, const uint8* key, uint8 len)
{
    uint16 seedValue = (uint16)(((uint16)seed[0U] << 8U) | seed[1U]);
    uint16 keyValue = (uint16)(((uint16)key[0U] << 8U) | key[1U]);

    return (Sec16_Derive(seedValue) == keyValue) ? TRUE : FALSE;
}

static const Uds_SecurityConfigType gSecConfig =
{
    0x01U,                  /*requestSeedLevel*/
    0x02U,                  /*sendKeyLevel*/
    2U,                     /*seedLength, key length follows*/
    Sec16_GetSeed,
    Sec16_VerifyKey
};

void UdsSec_Init(void)
{
    Uds_SetSecurityConfig(&gSecConfig);
}

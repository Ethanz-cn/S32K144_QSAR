/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: Mcu_stub.c
 * Description: Counts Mcu_PerformReset() calls so tests can assert when
 *              the UDS layer decided to reset (11 01 after TxConfirmation,
 *              10 02 handover to Boot immediately).
 *-----------------------------------------------------------------------------
 */

#include "Mcu.h"

static uint32 gResetCount = 0U;

void Mcu_PerformReset(void)
{
    gResetCount++;
}

uint32 McuStub_ResetCount(void)
{
    return gResetCount;
}

void McuStub_ResetClear(void)
{
    gResetCount = 0U;
}

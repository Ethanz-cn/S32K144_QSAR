/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: Mcu.h (stub)
 * Description: Stand-in for the MCAL Mcu.h on the host: Uds.c calls
 *              Mcu_PerformReset() for ECUReset (11) and for the 10 02
 *              handover to Boot. The stub just counts the calls so tests
 *              can assert reset timing. Also carries a small test-support
 *              API to read/clear the counter.
 *-----------------------------------------------------------------------------
 */

#ifndef MCU_H_STUB_H
#define MCU_H_STUB_H

#include "typedefs.h"

void Mcu_PerformReset(void);

/*---- host test support ----*/
uint32 McuStub_ResetCount(void);
void McuStub_ResetClear(void);

#endif /* MCU_H_STUB_H */

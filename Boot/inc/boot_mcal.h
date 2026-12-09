/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot_mcal.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 *-----------------------------------------------------------------------------
 */

#ifndef BOOT_MCAL_H
#define BOOT_MCAL_H

#include "typedefs.h"

/*5ms tick, incremented by Gpt_Notification (boot runs Gpt ch0 at 5ms to
drive the UDS main function cadence; the App restarts it at 100ms)*/
extern volatile uint32_t gBootTick5ms;

void Boot_InitMcal(void);
void Boot_EnableIrq_Boot(void);
void Boot_QuiesceMcal(void);

#endif

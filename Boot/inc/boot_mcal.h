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

/*100ms tick, incremented by Gpt_Notification (Gpt ch0 = 100ms timeout)*/
extern volatile uint32_t gBootTick100ms;

void Boot_InitMcal(void);
void Boot_EnableIrq_Boot(void);

#endif

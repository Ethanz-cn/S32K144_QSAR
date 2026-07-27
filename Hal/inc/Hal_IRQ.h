/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Hal_IRQ.h
 * Author: Ethan_z
 * CreateDate: 2026-07-27 21:11:45
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef HAL_IRQ_H
#define HAL_IRQ_H

#include "typedefs.h"

void Hal_IRQ_Enable(void);
uint8_t NVIC_EncodePriority_With_Group0(uint8_t prio, uint8_t sub_prio);


#endif
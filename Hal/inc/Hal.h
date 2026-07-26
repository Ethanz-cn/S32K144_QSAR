/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Hal.h
 * Author: Ethan_z
 * CreateDate: 2026-07-11 13:23:29
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef HAL_H
#define HAL_H

/*platform include*/
#include "typedefs.h"


void Hal_Init(void);
void Hal_IRQ_Enable(void);
uint8_t NVIC_EncodePriority_With_Group0(uint8_t prio, uint8_t sub_prio);
void Hal_DIO(void);
void Hal_LED(uint8_t channel, uint8_t state);
void Hal_ADC_SW(void);

#endif
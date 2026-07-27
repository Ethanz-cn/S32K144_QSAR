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
void Hal_Key(void);
void Hal_Led(uint8_t channel, uint8_t state);
void Hal_Adc_SW(void);

#endif
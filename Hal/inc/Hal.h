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

typedef enum
{
    LED_1_B = 1,
    LED_2_G = 2,
    LED_3_R = 3,
    LED_4_Y = 4

} Led_ChannelType;

void Hal_Init(void);
void Hal_Key(void);
void Hal_Led(Led_ChannelType channel, uint8_t state);
void Hal_Voltage_Read(void);
void Hal_Pwm(void);
void Hal_test(void);
// void Hal_Adc_SW(void);

#endif
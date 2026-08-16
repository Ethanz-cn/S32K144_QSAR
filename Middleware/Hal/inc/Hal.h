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

typedef enum
{
    Pwm_0 = 1,
    Pwm_1 = 2,
    Pwm_2 = 3,
    Pwm_3 = 4

} Pwm_Channel;

void Hal_Init(void);
void Hal_Key(void);
void Hal_Led(Led_ChannelType channel, uint8_t state);
void Hal_LED_1_B_Flip(void);
void Hal_LED_2_G_Flip(void);
void Hal_LED_3_R_Flip(void);
void Hal_LED_4_Y_Flip(void);
void Hal_Voltage_Read(void);
void Hal_Pwm(Pwm_Channel channel, uint16_t period, uint8_t dutyPercent);
void Hal_Icu_get_duty_period(void);
void Hal_Spi_test(void);
void Hal_CanWrite_test(void);
void Hal_test(void);
// void Hal_Adc_SW(void);

#endif
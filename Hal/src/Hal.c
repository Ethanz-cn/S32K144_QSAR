/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Hal.c
 * Author: Ethan_z
 * CreateDate: 2026-07-11 13:23:03
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "Hal.h"
#include "Hal_IRQ.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "CDD_I2c.h"
#include "Adc.h"
#include "Pwm.h"

Adc_CalibrationStatusType AdcCalibStatus;
Adc_ValueGroupType adc_buf[2];
uint16_t adc_voltage_mv[2];
uint8_t g_key[5];
// uint8_t AdcConvBusy = FALSE;

void Hal_Init(void)
{
    /*Mcu clock*/
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED);
    Mcu_DistributePllClock();
    Mcu_SetMode(McuModeSettingConf_0);

    /*IRQ*/
    Hal_IRQ_Enable();

    /*Peripherals init*/
    Port_Init(&Port_Config);
    I2c_Init(&I2c_Config);

    Adc_Init(&Adc_Config);
    Adc_Calibrate(ADC_UNIT_0, &AdcCalibStatus);
    Adc_SetupResultBuffer(AdcGroup_0, adc_buf);
    Adc_EnableGroupNotification(AdcGroup_0);
    Adc_StartGroupConversion(AdcGroup_0);

    Pwm_Init(&Pwm_Config);
}

void Hal_Key(void)
{
    g_key[0] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_1);
    g_key[1] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_2);
    g_key[2] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_3);
    g_key[3] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_4);
    g_key[4] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_5);
}

void Hal_Led(Led_ChannelType channel, uint8_t state)
{
    switch (channel)
    {
    case LED_1_B:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_1, state);
        break;
    case LED_2_G:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_2, state);
        break;
    case LED_3_R:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_3, state);
        break;
    case LED_4_Y:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_4, state);
        break;
    
    default:
        break;
    }
}

void Hal_Voltage_Read(void)
{
    adc_voltage_mv[0] = (3.3f) * 1000 / 4096 * adc_buf[0];
    adc_voltage_mv[1] = (3.3f) * 1000 / 4096 * adc_buf[1];

}

void Hal_Pwm(Pwm_Channel channel, uint16_t period, uint16_t value)
{
    /*
    default frequency of Pwm is set 10ms (8Mhz Peripheral Clock with PRESC_8)

    frequency is 10ms  --> period = 10000
    frequency is 20ms  --> period = 20000
    frequency is 30ms  --> period = 30000
    frequency is 40ms  --> period = 40000

    duty cycle is 0%   --> value = 0
    duty cycle is 50%  --> value = 0x4000
    duty cycle is 100% --> value = 0x8000
    */
    switch (channel)
    {
    case Pwm_0:
        Pwm_SetPeriodAndDuty(PwmChannel_0, period, value);
        break;
    case Pwm_1:
        Pwm_SetPeriodAndDuty(PwmChannel_1, period, value);
        break;
    case Pwm_2:
        Pwm_SetPeriodAndDuty(PwmChannel_2, period, value);
        break;
    case Pwm_3:
        Pwm_SetPeriodAndDuty(PwmChannel_3, period, value);
        break;
    
    default:
        break;
    }
}

void Hal_test(void)
{
    static uint8 Led_state[4];
    Hal_Key();
    Hal_Led(LED_1_B, Led_state[0]);
    Hal_Led(LED_2_G, Led_state[1]);
    Hal_Led(LED_3_R, Led_state[2]);
    Hal_Led(LED_4_Y, Led_state[3]);
    Hal_Voltage_Read();
    Hal_Pwm(Pwm_0, 20000, 0x1000);
    Hal_Pwm(Pwm_1, 20000, 0x2000);
    Hal_Pwm(Pwm_2, 20000, 0x3000);
    Hal_Pwm(Pwm_3, 20000, 0x4000);
}

// void Hal_Adc_SW(void)
// {
//     if(AdcConvBusy == FALSE)
//     {
//         Adc_StartGroupConversion(AdcGroup_0);
//         AdcConvBusy = TRUE;
//     }

// }


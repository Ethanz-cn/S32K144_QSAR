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

Adc_ValueGroupType adc_buf[2]; 
Adc_CalibrationStatusType AdcCalibStatus;
uint8_t AdcConvBusy = FALSE;

void Hal_Init(void)
{
    /*Mcu clock*/
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED);
    Mcu_DistributePllClock();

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
}

void Hal_Key(void)
{
    static uint8_t g_key[5] = {0};
    g_key[0] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_1);
    g_key[1] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_2);
    g_key[2] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_3);
    g_key[3] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_4);
    g_key[4] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_5);
}

void Hal_Led(uint8_t channel, uint8_t state)
{
    switch (channel)
    {
    case 1:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_1,state);
        break;
    case 2:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_2,state);
        break;
    case 3:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_3,state);
        break;
    case 4:
        Dio_WriteChannel(DioConf_DioChannel_MCU_LED_4,state);
        break;
    
    default:
        break;
    }
}

void Hal_Adc_SW(void)
{
    if(AdcConvBusy == FALSE)
    {
        Adc_StartGroupConversion(AdcGroup_0);
        AdcConvBusy = TRUE;
    }

}


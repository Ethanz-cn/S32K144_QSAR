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
#include "nvic.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "CDD_I2c.h"
#include "Adc.h"

Adc_ValueGroupType adc_buf[2]; 
Adc_CalibrationStatusType AdcCalibStatus;

void Hal_Init(void)
{
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED);
    Mcu_DistributePllClock();

    Hal_IRQ_Enable();

    Port_Init(&Port_Config);
    I2c_Init(&I2c_Config);

    Adc_Init(&Adc_Config);
    Adc_Calibrate(ADC_UNIT_0, &AdcCalibStatus);
    Adc_SetupResultBuffer(AdcGroup_0, adc_buf);
    Adc_StartGroupConversion(AdcGroup_0);
}

void Hal_IRQ_Enable(void)
{
    NVIC_SetPriorityGrouping(0);/* 0 means 7 bits for prio, 1 for sub-prio */
    NVIC_SetPriority(PDB0_IRQn, NVIC_EncodePriority_With_Group0(4,0));
    NVIC_EnableIRQ(PDB0_IRQn);

    NVIC_SetPriority(ADC0_IRQn, NVIC_EncodePriority_With_Group0(4,0));
    NVIC_EnableIRQ(ADC0_IRQn);
}

uint8_t NVIC_EncodePriority_With_Group0(uint8_t prio, uint8_t sub_prio)
{
    uint8_t prio_encode = (prio << 1) | sub_prio;
    return prio_encode;
}


void Hal_DIO(void)
{
    volatile static uint8_t g_key[5] = {0};
    volatile static uint8_t g_state = 0;
    g_key[0] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_1);
    g_key[1] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_2);
    g_key[2] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_3);
    g_key[3] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_4);
    g_key[4] = Dio_ReadChannel(DioConf_DioChannel_MCU_KEY_5);
    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_1,g_state);
    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_2,g_state);
    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_3,g_state);
    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_4,g_state);
}

void Hal_LED(uint8_t channel, uint8_t state)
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

void Hal_ADC_SW(void)
{
    // Adc_StartGroupConversion(AdcGroup_0);
    Adc_ReadGroup(AdcGroup_0, adc_buf);
    // while(Adc_GetGroupStatus(AdcGroup_0) != ADC_IDLE)
    // {

    // }

}

void ADC0_IRQHandler(void)
{
    Adc_Adc12bsarv2_EndGroupConvUnit0();
}

void Adc_Notification(void)
{
    Adc_ReadGroup(AdcGroup_0, adc_buf);
}
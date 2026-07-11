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
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"


void Hal_Init(void)
{
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED);
    Mcu_DistributePllClock();

    Port_Init(&Port_Config);
}

volatile uint8_t g_key[5] = {0};
volatile uint8_t g_state = 0;

void Hal_DIO(void)
{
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
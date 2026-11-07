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
#include "Critical.h"
#include "Hal_IRQ.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "CDD_I2c.h"
#include "Adc.h"
#include "Pwm.h"
#include "Icu.h"
#include "Gpt.h"
#include "Spi.h"
#include "Can.h"

Adc_CalibrationStatusType AdcCalibStatus;
Adc_ValueGroupType adc_buf[2];
Icu_DutyCycleType icu_data[2];
uint16_t adc_voltage_mv[2];
uint8_t g_key[5];
boolean NewSampleFlag_IcuChannel_0 = FALSE;
boolean NewSampleFlag_IcuChannel_2 = FALSE;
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
    Spi_Init(&Spi_Config);

    Adc_Init(&Adc_Config);
    Adc_Calibrate(ADC_UNIT_0, &AdcCalibStatus);
    Adc_SetupResultBuffer(AdcGroup_0, adc_buf);
    Adc_EnableGroupNotification(AdcGroup_0);
    Adc_StartGroupConversion(AdcGroup_0);

    Pwm_Init(&Pwm_Config);
    Icu_Init(&Icu_Config);
    Icu_EnableNotification(IcuChannel_0);
	Icu_StartSignalMeasurement(IcuChannel_0);
    Icu_EnableNotification(IcuChannel_2);
	Icu_StartSignalMeasurement(IcuChannel_2);

    Gpt_Init(&Gpt_Config);
    /*Start the timer and set it to Running state with a timeout of 100ms*/
    /*  Counter = ( Timeout * Tfrec ) / Preescler
        Counter = ( 0.100 * 4MHz ) / 1 = 400,000      */
    Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannelConfiguration_0, 400000u);
    /*Enable notifications, Gpt_TimeoutCallback will be called on each timeout*/
    Gpt_EnableNotification(GptConf_GptChannelConfiguration_GptChannelConfiguration_0);

    Can_Init(&Can_Config);
    Can_SetControllerMode(CanConf_CanController_CanController_0, CAN_CS_STARTED);
    /*CAN1 is dedicated to J1939 (250k, FlexCAN_B)*/
    Can_SetControllerMode(CanConf_CanController_CanController_1, CAN_CS_STARTED);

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

void Hal_LED_1_B_Flip(void)
{
    Dio_FlipChannel(DioConf_DioChannel_MCU_LED_1);
}

void Hal_LED_2_G_Flip(void)
{
    Dio_FlipChannel(DioConf_DioChannel_MCU_LED_2);
}

void Hal_LED_3_R_Flip(void)
{
    Dio_FlipChannel(DioConf_DioChannel_MCU_LED_3);
}

void Hal_LED_4_Y_Flip(void)
{
    Dio_FlipChannel(DioConf_DioChannel_MCU_LED_4);
}

void Hal_Voltage_Read(void)
{
    Adc_ValueGroupType adc_temp[2];
    DISABLE_INTERRUPTS();
    adc_temp[0] = adc_buf[0];
    adc_temp[1] = adc_buf[1];
    ENABLE_INTERRUPTS();
    adc_voltage_mv[0] = (3.3f) * 1000 / 4096 * adc_temp[0];
    adc_voltage_mv[1] = (3.3f) * 1000 / 4096 * adc_temp[1];
}

void Hal_Pwm(Pwm_Channel channel, uint16_t period, uint8_t dutyPercent)
{
    /*
    default frequency of Pwm is set 10ms (8Mhz Peripheral Clock with PRESC_8)

    frequency is 10ms  --> period = 10000
    frequency is 20ms  --> period = 20000
    frequency is 30ms  --> period = 30000
    frequency is 40ms  --> period = 40000

    dutyPercent range: 0 ~ 100
    duty cycle is 0%    --> dutyPercent = 0    --> pwmValue = 0     
    duty cycle is 50%   --> dutyPercent = 50   --> pwmValue = 0x4000
    duty cycle is 100%  --> dutyPercent = 100  --> pwmValue = 0x8000
    */
    uint16_t pwmValue;

    if(dutyPercent >= 100U)
    {
        pwmValue = 0x8000U;
    }
    else
    {
        pwmValue = (uint32_t)dutyPercent * 0x8000U / 100U;
    }

    switch (channel)
    {
    case Pwm_0:
        Pwm_SetPeriodAndDuty(PwmChannel_0, period, pwmValue);
        break;
    case Pwm_1:
        Pwm_SetPeriodAndDuty(PwmChannel_1, period, pwmValue);
        break;
    case Pwm_2:
        Pwm_SetPeriodAndDuty(PwmChannel_2, period, pwmValue);
        break;
    case Pwm_3:
        Pwm_SetPeriodAndDuty(PwmChannel_3, period, pwmValue);
        break;
    
    default:
        break;
    }
}

void Hal_Icu_get_duty_period(void)
{
    if(NewSampleFlag_IcuChannel_0 == TRUE)
    {
        Icu_GetDutyCycleValues(IcuChannel_0, &icu_data[0]);
        NewSampleFlag_IcuChannel_0 = FALSE;
    }
    if(NewSampleFlag_IcuChannel_2 == TRUE)
    {
        Icu_GetDutyCycleValues(IcuChannel_2, &icu_data[1]);
        NewSampleFlag_IcuChannel_2 = FALSE;
    }
}

void Hal_Spi_test(void)
{
    static Spi_DataBufferType TxBuffer[4];
    static Spi_DataBufferType RxBuffer[4];

    TxBuffer[0] = 0xAA;
    TxBuffer[1] = 0xAA;
    TxBuffer[2] = 0xAA;
    TxBuffer[3] = 0xAA;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, TxBuffer, RxBuffer, 4);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

void Hal_CanWrite_test(void)
{
    Can_PduType PduInfo;
    Std_ReturnType result;
    static uint8 Can_au8Sdu8bytes[8U] = {0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U, 0x11U, 0x12U};

    /*Fill the structure with the information to be transmitted*/
    PduInfo.id = 0x123u;
    PduInfo.swPduHandle = 0u;
    PduInfo.length = 8u;
    PduInfo.sdu = Can_au8Sdu8bytes;

    Can_au8Sdu8bytes[0]++;

    result = Can_Write(CanHardwareObject_Tx, &PduInfo);
}

void Hal_test(void)
{
    static uint8_t Led_state[4];
    static uint8_t Pwm_duty[4];
    Hal_Key();
    Hal_Led(LED_1_B, Led_state[0]);
    Hal_Led(LED_2_G, Led_state[1]);
    Hal_Led(LED_3_R, Led_state[2]);
    Hal_Led(LED_4_Y, Led_state[3]);
    Hal_Voltage_Read();
    Hal_Pwm(Pwm_0, 20000, Pwm_duty[0]);
    Hal_Pwm(Pwm_1, 20000, Pwm_duty[1]);
    Hal_Pwm(Pwm_2, 20000, Pwm_duty[2]);
    Hal_Pwm(Pwm_3, 20000, Pwm_duty[3]);
    Hal_Icu_get_duty_period();
    // Hal_Spi_test();
    // Hal_CanWrite_test();
}

// void Hal_Adc_SW(void)
// {
//     if(AdcConvBusy == FALSE)
//     {
//         Adc_StartGroupConversion(AdcGroup_0);
//         AdcConvBusy = TRUE;
//     }

// }


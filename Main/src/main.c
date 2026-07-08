/**
*    @file        main.c
*    @version     1.0.1
*
*    @brief       Integration Framework -  main function
*     
*    (c) Copyright 2006-2016 Freescale Semiconductor, Inc. 
*       Copyright 2017-2018 NXP
*    All Rights Reserved.
*
*    This file contains sample code only. It is not part of the production code deliverables.
*/       
/*=================================================================================================
*    Platform      :      ARM
*    Build Version :      S32K14x_MCAL_1_0_1_RTM_ASR_REL_4_3_REV_0001_20190620
*
==================================================================================================*/
/*==================================================================================================
====================================================================================================*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
                                         INCLUDE FILES
 1) system and project includes
 2) needed interfaces from external units
 3) internal and external interfaces from this unit
==================================================================================================*/
#include "main_includes.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"


/*==================================================================================================
                                        LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
                                      FILE VERSION CHECKS
==================================================================================================*/


/*==================================================================================================
                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/


/*==================================================================================================
                                       LOCAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
                                       LOCAL VARIABLES
==================================================================================================*/


/*==================================================================================================
                                       GLOBAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
                                       GLOBAL VARIABLES
==================================================================================================*/

/**
@brief This is the global variable that holds all the sample app specific data
*/
/*
extern volatile SampleAppData_T  stSampleAppData;
static SampleAppData_T * p_stSampleAppData = (SampleAppData_T *)&stSampleAppData;
*/

/*==================================================================================================
                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
                                       LOCAL FUNCTIONS
==================================================================================================*/


/*==================================================================================================
                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
@brief   Main function of the sample application using Leds.
@details The sample configures the processor and uses leds and keys from the mainboard the following way:
                LED1 - Light intensity controlled by Potentiometer
                LED2 - Will stay ON while Key1 is pressed and will go OFF when watchdog will run out
                LED3 - Blinking driven by GPT
                LED4 - Always ON
                KEY1 - disable watchdog and switch on the LED2
          The function will never return.
@return Returns ok
@retval 0 - Ok
@pre None
@post None
*/
volatile uint32_t g_cnt;
volatile uint8_t g_key[5] = {0};
volatile uint8_t g_state = 0;
int main(void)
{
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED);
    Mcu_DistributePllClock();

    Port_Init(&Port_Config);


    while(1)
    {
        g_cnt++;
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
    return 0;
}

#ifdef __cplusplus
}
#endif

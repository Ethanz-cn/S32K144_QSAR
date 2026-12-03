/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot_mcal.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Boot-owned MCAL bring-up and boot-needed interrupt handlers.
 *              Kept out of Middleware/Hal on purpose: a shared Hal.o drags
 *              the whole App peripheral set (Adc/Icu/Spi/...) into the boot
 *              link through archive-scan and the vector table gc roots.
 *              Boot set: Mcu + Port + CAN0 (UDS flashing) + Gpt (timing)
 *              + I2c (OLED status display).
 *-----------------------------------------------------------------------------
 */

#include "boot_mcal.h"
#include "Mcu.h"
#include "Port.h"
#include "Can.h"
#include "Gpt.h"
#include "CDD_I2c.h"
#include "nvic.h"

/*100ms tick incremented by Gpt_Notification, base for future UDS timeouts
(S3 server timer, TP N_Cr/N_Bs...) and for blinking the boot screen*/
volatile uint32_t gBootTick100ms = 0U;

static uint8_t Boot_EncodePriorityWithGroup0(uint8_t prio, uint8_t sub_prio)
{
    return (uint8_t)((prio << 1) | sub_prio);
}

/*Necessary MCAL bring-up for the boot path: core clock, pins, CAN0 (UDS
flashing), Gpt (timing) and I2c (OLED). App-only peripherals (Spi for the
W25Qxx, Adc, Pwm, Icu) are NOT initialized here so their drivers are never
pulled into the boot link. The App re-runs the full init after the jump.*/
void Boot_InitMcal(void)
{
    /*Mcu clock*/
    Mcu_Init(&Mcu_Config);
    Mcu_InitClock(McuConf_McuClockSettingConfig_McuClockSettingConfig_0);
    while(Mcu_GetPllStatus() != MCU_PLL_LOCKED)
    {
        /*wait for PLL*/
    }
    Mcu_DistributePllClock();
    Mcu_SetMode(McuModeSettingConf_0);

    Boot_EnableIrq_Boot();

    /*Peripherals init*/
    Port_Init(&Port_Config);
    I2c_Init(&I2c_Config);

    Gpt_Init(&Gpt_Config);
    /*Start the timer in running state with a timeout of 100ms:
      Counter = ( Timeout * Tfrec ) / Prescaler = ( 0.100 * 4MHz ) / 1 = 400000*/
    Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannelConfiguration_0, 400000u);
    Gpt_EnableNotification(GptConf_GptChannelConfiguration_GptChannelConfiguration_0);

    Can_Init(&Can_Config);
    Can_SetControllerMode(CanConf_CanController_CanController_0, CAN_CS_STARTED);
}

/*CAN0 (UDS flashing) + LPIT0 (Gpt timing). The rest belongs to the App*/
void Boot_EnableIrq_Boot(void)
{
    NVIC_SetPriorityGrouping(0);/* 0 means 7 bits for prio, 1 for sub-prio */

    NVIC_SetPriority(LPIT0_Ch0_IRQn, Boot_EncodePriorityWithGroup0(5,0));
    NVIC_EnableIRQ(LPIT0_Ch0_IRQn);

    NVIC_SetPriority(CAN0_ORed_0_15_MB_IRQn, Boot_EncodePriorityWithGroup0(5,0));
    NVIC_EnableIRQ(CAN0_ORed_0_15_MB_IRQn);
    NVIC_SetPriority(CAN0_ORed_16_31_MB_IRQn, Boot_EncodePriorityWithGroup0(5,0));
    NVIC_EnableIRQ(CAN0_ORed_16_31_MB_IRQn);
}

/*Interrupt handlers: boot keeps its own strong definitions. The App keeps
its copies in Hal_IRQ.c (the two images never link together)*/
void CAN0_ORed_0_15_MB_IRQHandler(void)
{
    Can_IsrFCA_MB_00_15();
}

void CAN0_ORed_16_31_MB_IRQHandler(void)
{
    Can_IsrFCA_MB_16_31();
}

void LPIT0_Ch0_IRQHandler(void)
{
    Gpt_LPit_ProcessCommonInterrupt(LPIT_0_CH_0);
}

/*Same function name as the App version: it is the notification configured
in the shared Gpt config, so the symbol must exist in every image*/
void Gpt_Notification(void)
{
    gBootTick100ms++;
}

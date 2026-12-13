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
volatile uint32_t gBootTick5ms = 0U;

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
    /*Start the timer as a 5ms tick for the UDS main function cadence
    (UDS_MAIN_FUNCTION_PERIOD_MS = 5): 0.005 * 4MHz = 20000 ticks. The
    App restarts the same channel with 400000 (100ms) after the jump, the
    shared EB config itself is untouched*/
    Gpt_StartTimer(GptConf_GptChannelConfiguration_GptChannelConfiguration_0, 20000u);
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

/*Quiesce what Boot_InitMcal armed, called from Boot_JumpToApp right before
the handover. Why this is mandatory: the App unmasks interrupts (cpsie i in
Reset_Handler) long before its own Mcu/Gpt/Can init runs, and Mcu_InitClock
-> Mcu_PCC_PeripheralConfig disables every peripheral clock gate (CGC bit)
before re-enabling it. A live boot LPIT0 tick landing inside that gate-off
window makes the App's own Gpt ISR read LPIT0 registers through a disabled
clock - bus error, HardFault, and the App never comes up (the OLED keeps
showing the boot screen). Order matters too: PRIMASK only holds a line
until the App's cpsie i, so the sources must stop first (no re-pending
behind the NVIC masks) and any already-pending line must be cleared
(nvic.h carries no ClearPending API - ICPR is written directly, same
pattern as the raw ISER/ICER access in nvic.c)*/
void Boot_QuiesceMcal(void)
{
    /*LPIT0 ch0 (the 5ms UDS tick): Gpt_StopTimer clears TEN (counter
    stops, no new timeouts can arise) and clears the stale TIF (w1c) in
    one call - after this the interrupt line cannot assert again*/
    Gpt_StopTimer(GptConf_GptChannelConfiguration_GptChannelConfiguration_0);

    /*CAN0: freeze the controller (no MB completions / RX while the App
    brings up). Synchronous IPW call; the App's Can_Init soft-reset
    re-owns the module afterwards*/
    (void)Can_SetControllerMode(CanConf_CanController_CanController_0,
                                CAN_CS_STOPPED);

    /*NVIC: disable the three lines this image enabled, then clear anything
    already pending - a tick or frame that arrived before this point would
    otherwise be taken by the App on its first cpsie i, before its drivers
    exist (same crash class as the LPIT0 gate-off window above)*/
    NVIC_DisableIRQ(LPIT0_Ch0_IRQn);
    NVIC_DisableIRQ(CAN0_ORed_0_15_MB_IRQn);
    NVIC_DisableIRQ(CAN0_ORed_16_31_MB_IRQn);
    S32_NVIC->ICPR[(((uint32_t)LPIT0_Ch0_IRQn) >> 5U)] =
        (1UL << (((uint32_t)LPIT0_Ch0_IRQn) & 31UL));
    S32_NVIC->ICPR[(((uint32_t)CAN0_ORed_0_15_MB_IRQn) >> 5U)] =
        (1UL << (((uint32_t)CAN0_ORed_0_15_MB_IRQn) & 31UL));
    S32_NVIC->ICPR[(((uint32_t)CAN0_ORed_16_31_MB_IRQn) >> 5U)] =
        (1UL << (((uint32_t)CAN0_ORed_16_31_MB_IRQn) & 31UL));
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
in the shared Gpt config, so the symbol must exist in every image. Boot
runs the channel at 5ms, so this is the UDS main function tick*/
void Gpt_Notification(void)
{
    gBootTick5ms++;
}

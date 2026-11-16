/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: Hal_IRQ.c
 * Author: Ethan_z
 * CreateDate: 2026-07-27 21:09:14
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "Hal_IRQ.h"
#include "nvic.h"
#include "Adc.h"
#include "Icu.h"
#include "Gpt.h"
#include "Can.h"

extern Adc_ValueGroupType adc_buf[2];
extern Icu_DutyCycleType icu_data[2];
extern boolean NewSampleFlag_IcuChannel_0;
extern boolean NewSampleFlag_IcuChannel_2;
// extern uint8_t AdcConvBusy;

void Hal_IRQ_Enable(void)
{
    NVIC_SetPriorityGrouping(0);/* 0 means 7 bits for prio, 1 for sub-prio */

    NVIC_SetPriority(ADC0_IRQn, NVIC_EncodePriority_With_Group0(4,0));
    NVIC_EnableIRQ(ADC0_IRQn);

    NVIC_SetPriority(FTM0_Ch0_Ch1_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(FTM0_Ch0_Ch1_IRQn);
    NVIC_SetPriority(FTM0_Ch2_Ch3_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(FTM0_Ch2_Ch3_IRQn);

    NVIC_SetPriority(LPIT0_Ch0_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(LPIT0_Ch0_IRQn);

    NVIC_SetPriority(CAN0_ORed_0_15_MB_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(CAN0_ORed_0_15_MB_IRQn);
    NVIC_SetPriority(CAN0_ORed_16_31_MB_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(CAN0_ORed_16_31_MB_IRQn);

    /*CAN1 (J1939) only has the 0-15 MB ORed interrupt line on S32K144*/
    NVIC_SetPriority(CAN1_ORed_0_15_MB_IRQn, NVIC_EncodePriority_With_Group0(5,0));
    NVIC_EnableIRQ(CAN1_ORed_0_15_MB_IRQn);

}

uint8_t NVIC_EncodePriority_With_Group0(uint8_t prio, uint8_t sub_prio)
{
    uint8_t prio_encode = (prio << 1) | sub_prio;
    return prio_encode;
}

void ADC0_IRQHandler(void)
{
    Adc_Adc12bsarv2_EndGroupConvUnit0();
}

void Adc_Notification(void)
{
    Adc_ReadGroup(AdcGroup_0, adc_buf);
    // AdcConvBusy = FALSE;
}

void FTM0_Ch0_Ch1_IRQHandler(void)
{
    Icu_Ftm_ProcessInterrupt(ICU_FTM_0_CH_0);
    Icu_Ftm_ProcessInterrupt(ICU_FTM_0_CH_1);
    NewSampleFlag_IcuChannel_0 = TRUE;
}

void FTM0_Ch2_Ch3_IRQHandler(void)
{
    Icu_Ftm_ProcessInterrupt(ICU_FTM_0_CH_2);
    Icu_Ftm_ProcessInterrupt(ICU_FTM_0_CH_3);
    NewSampleFlag_IcuChannel_2 = TRUE;
}

void LPIT0_Ch0_IRQHandler(void)
{
    Gpt_LPit_ProcessCommonInterrupt(LPIT_0_CH_0);
}

void CAN0_ORed_0_15_MB_IRQHandler(void)
{
    Can_IsrFCA_MB_00_15();
}

void CAN0_ORed_16_31_MB_IRQHandler(void)
{
    Can_IsrFCA_MB_16_31();
}

void CAN1_ORed_0_15_MB_IRQHandler(void)
{
    Can_IsrFCB_MB_00_15();
}

void Gpt_Notification(void)
{  
    static uint16_t gpt_cnt;
    gpt_cnt++;
    // Hal_LED_1_B_Flip();
    // Hal_LED_2_G_Flip();
    // Hal_LED_3_R_Flip();
    // Hal_LED_4_Y_Flip();
}

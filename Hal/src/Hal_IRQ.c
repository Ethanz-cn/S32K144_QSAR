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

extern Adc_ValueGroupType adc_buf[2]; 
// extern uint8_t AdcConvBusy;

void Hal_IRQ_Enable(void)
{
    NVIC_SetPriorityGrouping(0);/* 0 means 7 bits for prio, 1 for sub-prio */

    NVIC_SetPriority(ADC0_IRQn, NVIC_EncodePriority_With_Group0(4,0));
    NVIC_EnableIRQ(ADC0_IRQn);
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
/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: Flex_Can.c
 * Author: Ethan_z
 * CreateDate: 2026-08-16 16:54:23
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "Flex_Can.h"
#include "Manual_CanIf.h"

void Flex_CanRxQueueInit(void)
{
    CanIf_RxQueueInit();
}

void Flex_CanTransmit(void)
{
    CanIf_transmit();

}
boolean Flex_CanGetRxFrame(void)
{
    boolean result = FALSE;
    static volatile Can_IdType Canid;
    static volatile uint8 CanRxbuf[8U];
    PduLengthType len;
    result = CanIf_GetRxFrame(&Canid, CanRxbuf, &len);
}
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

void Flex_CanTransmit(void)
{
    CanIf_transmit();
}
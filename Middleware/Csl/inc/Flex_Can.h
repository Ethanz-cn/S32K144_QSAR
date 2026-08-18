/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Csl
 * FileName: Flex_Can.h
 * Author: Ethan_z
 * CreateDate: 2026-08-16 16:55:19
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef FLEX_CAN_H
#define FLEX_CAN_H

#include "typedefs.h"

void Flex_CanRxQueueInit(void);
void Flex_CanTransmit(void);
boolean Flex_CanGetRxFrame(void);

#endif
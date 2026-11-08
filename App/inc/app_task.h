/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: app_task.h
 * Author: Ethan_z
 * CreateDate: 2026-07-11 15:05:19
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef APP_TASK_H
#define APP_TASK_H

#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
#include "api.h"

void RTOS_CyclicTask_1ms(void *argument);
void RTOS_CyclicTask_5ms(void *argument);
void RTOS_CyclicTask_10ms(void *argument);
void RTOS_OLEDTask_50ms(void *argument);
void RTOS_CyclicTask_J1939(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

#endif
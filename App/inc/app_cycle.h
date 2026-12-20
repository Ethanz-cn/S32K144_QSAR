/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: app_cycle.h
 * Author: Ethan_z
 * CreateDate: 2026-12-17
 * Description: ASW scheduling entry points of the App: the implementations
 *              behind the RTOS_CyclicTasks callback table the Rtos/
 *              CyclicTasks skeleton calls every cycle (ex app_task.c task
 *              bodies). Business content only - the App may call Middleware
 *              services directly and keep its yielding waits (ext_flash.c).
 *-----------------------------------------------------------------------------
 */

#ifndef APP_CYCLE_H
#define APP_CYCLE_H

#include "typedefs.h"

/*1ms cycle: heartbeat counter (debugger watch variable g_1ms_cnt, also the
Security Access seed source, uds_sec.c)*/
void App_Task_1ms_Run(void);

/*5ms cycle: UDS/CanTp/DID services; init arms them once before the first
request can be answered (rx queue, DID restore, security gate, App role)*/
void App_Task_5ms_Init(void);
void App_Task_5ms_Run(void);

/*10ms cycle: cyclic CAN test frames + W25Qxx harness + the J1939 stack
(init = address claiming; run = cyclic stack service + CAN work). NOTE:
the J1939 library blocks this task up to ~100ms during TP BAM sessions*/
void App_Task_10ms_Init(void);
void App_Task_10ms_Run(void);

/*50ms cycle: OLED first frame ("RUN:A/B" slot line) + heartbeat counter;
the init carries the display power-up pacing (two osDelay(50))*/
void App_Task_50ms_Init(void);
void App_Task_50ms_Run(void);

/*100ms cycle: heartbeat counter (debugger watch variable g_100ms_cnt)*/
void App_Task_100ms_Run(void);

#endif /* APP_CYCLE_H */

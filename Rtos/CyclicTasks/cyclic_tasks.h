/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Rtos (CyclicTasks)
 * FileName: cyclic_tasks.h
 * Author: Ethan_z
 * CreateDate: 2026-12-17
 * Description: Generic periodic task skeleton of the RTOS layer. Creates the
 *              1/5/10/50/100ms cyclic threads; each thread calls its ASW
 *              scheduling entry points through the RTOS_CyclicTasks callback
 *              table - the implementations live in the App (App/src/
 *              app_cycle.c), assembled in main.c. The skeleton holds no
 *              App/Middleware symbols, so the layer dependency stays one-way
 *              downward: App -> {Rtos, Middleware} -> Mcal.
 *-----------------------------------------------------------------------------
 */

#ifndef CYCLIC_TASKS_H
#define CYCLIC_TASKS_H

/*ASW scheduling entry points, implemented in the App. init runs once before
the cyclic loop (may be NULL to skip), run runs every cycle (may be NULL to
keep the slot reserved, e.g. task100ms)*/
typedef struct
{
    void (*init)(void);
    void (*run)(void);
} RTOS_TaskCbs;

/*One slot per periodic thread created by RTOS_CyclicTasks_Create*/
typedef struct
{
    RTOS_TaskCbs task1ms;
    RTOS_TaskCbs task5ms;
    RTOS_TaskCbs task10ms;
    RTOS_TaskCbs task50ms;
    RTOS_TaskCbs task100ms;
} RTOS_CyclicTasks;

/*Create all cyclic threads. Call between osKernelInitialize() and
osKernelStart(); tasks must stay valid (main.c passes a static const table).
Every thread body lives here, the periods/priorities are fixed (see
cyclic_tasks.c)*/
void RTOS_CyclicTasks_Create(const RTOS_CyclicTasks* tasks);

#endif /* CYCLIC_TASKS_H */

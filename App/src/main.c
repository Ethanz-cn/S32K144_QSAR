/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: main.c
 * Author: Ethan_z
 * CreateDate: 2026-07-11
 * Description: Application image entry point: Middleware bring-up, A/B slot
 *              handshake consume, RTOS kernel bootstrap and cyclic thread
 *              creation. Originally adapted from the NXP S32K144EBS sample
 *              main (c) Freescale/NXP, rewritten for this project.
 *-----------------------------------------------------------------------------
 */

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
                                         INCLUDE FILES
 1) system and project includes
 2) needed interfaces from external units
 3) internal and external interfaces from this unit
==================================================================================================*/
#include "main_includes.h"
#include "image_info.h"
#include "app_cycle.h"      /*ASW scheduling entry points (the callback table)*/
#include "cyclic_tasks.h"   /*Rtos/CyclicTasks: periodic thread skeleton*/
#include "cmsis_os.h"       /*osKernelInitialize/osKernelStart*/

/*==================================================================================================
                                        LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
                                      FILE VERSION CHECKS
==================================================================================================*/


/*==================================================================================================
                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/


/*==================================================================================================
                                       LOCAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
                                       LOCAL VARIABLES
==================================================================================================*/


/*==================================================================================================
                                       GLOBAL CONSTANTS
==================================================================================================*/


/*==================================================================================================
                                       GLOBAL VARIABLES
==================================================================================================*/

/**
@brief A/B slot this image runs from (APP_SLOT_A/APP_SLOT_B, Common/AppSlots.h),
       consumed once from the Boot handshake before the RTOS starts - the
       50ms cycle first frame formats it into the OLED runtime line
       (App/src/app_cycle.c, App/inc/image_info.h).
*/
uint8 g_appRunningSlot = APP_SLOT_NONE;

/*==================================================================================================
                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/


/*==================================================================================================
                                       LOCAL FUNCTIONS
==================================================================================================*/

/**
@brief ASW scheduling table: entry point implementations in App/src/app_cycle.c,
       consumed by the Rtos/CyclicTasks periodic skeleton. init runs once per
       task, run every cycle; NULL_PTR entries are skipped by the skeleton
       (task1ms/task100ms have no init job).
*/
static const RTOS_CyclicTasks g_cyclicTasks =
{
    .task1ms   = {NULL_PTR,           App_Task_1ms_Run},
    .task5ms   = {App_Task_5ms_Init,  App_Task_5ms_Run},
    .task10ms  = {App_Task_10ms_Init, App_Task_10ms_Run},
    .task50ms  = {App_Task_50ms_Init, App_Task_50ms_Run},
    .task100ms = {NULL_PTR,           App_Task_100ms_Run},
};

/*==================================================================================================
                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
@brief   Application image entry point.
@details Brings up the Middleware (Hal_Init), consumes the A/B slot handover
         the Boot wrote before the jump, then hands over to the RTOS: kernel
         initialization, creation of the 1/5/10/50/100ms cyclic threads
         (Rtos/CyclicTasks skeleton, driven by g_cyclicTasks above with the
         ASW entry points of App/src/app_cycle.c) and scheduler start.
@return  Never returns (osKernelStart does not come back).
*/

int main(void)
{

    Hal_Init();

    /*A/B slot handshake consume: must run before anything can overwrite
    the block (the UDS 10 02 flashing handover writes it, App/src/image_info.c
    documents the protocol) - the 50ms cycle first frame formats it only*/
    g_appRunningSlot = App_GetRunningSlot();

    osKernelInitialize();

    /*Create the 1/5/10/50/100ms cyclic threads (Rtos/CyclicTasks skeleton);
    the bodies call the ASW entry points of g_cyclicTasks above (implementations
    in App/src/app_cycle.c, incl. the J1939 stack service in the 10ms slot)*/
    RTOS_CyclicTasks_Create(&g_cyclicTasks);

    /* Start scheduler */
    osKernelStart();

    while(1)
    {

    }
    return 0;
}

#ifdef __cplusplus
}
#endif

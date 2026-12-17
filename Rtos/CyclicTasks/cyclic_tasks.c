/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Rtos (CyclicTasks)
 * FileName: cyclic_tasks.c
 * Author: Ethan_z
 * CreateDate: 2026-12-17
 * Description: Generic periodic task skeleton (thread attrs/stacks moved
 *              verbatim from Ex App/src/app_task.c). The bodies only invoke
 *              the ASW scheduling entry points handed over via the callback
 *              table - business content lives in the App, so this module
 *              stays free of App/Middleware includes.
 *-----------------------------------------------------------------------------
 */

/* Includes ------------------------------------------------------------------*/
#include "cyclic_tasks.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "task.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
typedef StaticTask_t osStaticThreadDef_t;
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/*ASW entry point table, injected by main() through RTOS_CyclicTasks_Create*/
static const RTOS_CyclicTasks* g_tasks;
/* USER CODE END Variables */

/* Definitions for CyclicTask_1ms */
osThreadId_t CyclicTask_1msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t RTOS_CyclicTaskBuffer[ 512 ];
osStaticThreadDef_t RTOS_CyclicTaskControlBlock;
const osThreadAttr_t CyclicTask_1ms_attributes = {
  .name = "CyclicTask_1ms",
  .cb_mem = &RTOS_CyclicTaskControlBlock,
  .cb_size = sizeof(RTOS_CyclicTaskControlBlock),
  .stack_mem = &RTOS_CyclicTaskBuffer[0],
  .stack_size = sizeof(RTOS_CyclicTaskBuffer),
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for CyclicTask_5ms */
osThreadId_t CyclicTask_5msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t CyclicTask_5msBuffer[ 512 ];
osStaticThreadDef_t CyclicTask_5msControlBlock;
const osThreadAttr_t CyclicTask_5ms_attributes = {
  .name = "CyclicTask_5ms",
  .cb_mem = &CyclicTask_5msControlBlock,
  .cb_size = sizeof(CyclicTask_5msControlBlock),
  .stack_mem = &CyclicTask_5msBuffer[0],
  .stack_size = sizeof(CyclicTask_5msBuffer),
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for CyclicTask_10ms */
osThreadId_t CyclicTask_10msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t CyclicTask_10msBuffer[ 512 ];
osStaticThreadDef_t CyclicTask_10msControlBlock;
const osThreadAttr_t CyclicTask_10ms_attributes = {
  .name = "CyclicTask_10ms",
  .cb_mem = &CyclicTask_10msControlBlock,
  .cb_size = sizeof(CyclicTask_10msControlBlock),
  .stack_mem = &CyclicTask_10msBuffer[0],
  .stack_size = sizeof(CyclicTask_10msBuffer),
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for CyclicTask_50ms */
osThreadId_t CyclicTask_50msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t CyclicTask_50msBuffer[ 512 ];
osStaticThreadDef_t CyclicTask_50msControlBlock;
const osThreadAttr_t CyclicTask_50ms_attributes = {
  .name = "CyclicTask_50ms",
  .cb_mem = &CyclicTask_50msControlBlock,
  .cb_size = sizeof(CyclicTask_50msControlBlock),
  .stack_mem = &CyclicTask_50msBuffer[0],
  .stack_size = sizeof(CyclicTask_50msBuffer),
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for CyclicTask_100ms */
osThreadId_t CyclicTask_100msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t CyclicTask_100msBuffer[ 512 ];
osStaticThreadDef_t CyclicTask_100msControlBlock;
const osThreadAttr_t CyclicTask_100ms_attributes = {
  .name = "CyclicTask_100ms",
  .cb_mem = &CyclicTask_100msControlBlock,
  .cb_size = sizeof(CyclicTask_100msControlBlock),
  .stack_mem = &CyclicTask_100msBuffer[0],
  .stack_size = sizeof(CyclicTask_100msBuffer),
  .priority = (osPriority_t) osPriorityBelowNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
static void CyclicTask_1ms(void *argument);
static void CyclicTask_5ms(void *argument);
static void CyclicTask_10ms(void *argument);
static void CyclicTask_50ms(void *argument);
static void CyclicTask_100ms(void *argument);
/* USER CODE END FunctionPrototypes */

/**
  * @brief  Create the cyclic threads (Rtos/CyclicTasks skeleton)
  * @param  tasks: ASW entry point table, implementations in App/src/app_cycle.c
  * @retval None
  */
void RTOS_CyclicTasks_Create(const RTOS_CyclicTasks* tasks)
{
  g_tasks = tasks;

  /* Create the thread(s) */

  /* creation of CyclicTask_1ms */
  CyclicTask_1msHandle = osThreadNew(CyclicTask_1ms, NULL, &CyclicTask_1ms_attributes);

  /* creation of CyclicTask_5ms */
  CyclicTask_5msHandle = osThreadNew(CyclicTask_5ms, NULL, &CyclicTask_5ms_attributes);

  /* creation of CyclicTask_10ms */
  CyclicTask_10msHandle = osThreadNew(CyclicTask_10ms, NULL, &CyclicTask_10ms_attributes);

  /* creation of CyclicTask_50ms */
  CyclicTask_50msHandle = osThreadNew(CyclicTask_50ms, NULL, &CyclicTask_50ms_attributes);

  /* creation of CyclicTask_100ms */
  CyclicTask_100msHandle = osThreadNew(CyclicTask_100ms, NULL, &CyclicTask_100ms_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */
}


/*1ms cycle*/
static void CyclicTask_1ms(void *argument)
{
    if(g_tasks->task1ms.init != NULL)
    {
        g_tasks->task1ms.init();
    }
    for(;;)
    {
        if(g_tasks->task1ms.run != NULL)
        {
            g_tasks->task1ms.run();
        }
        osDelay(1);
    }
}


/*5ms cycle*/
static void CyclicTask_5ms(void *argument)
{
    if(g_tasks->task5ms.init != NULL)
    {
        g_tasks->task5ms.init();
    }
    for(;;)
    {
        if(g_tasks->task5ms.run != NULL)
        {
            g_tasks->task5ms.run();
        }
        osDelay(5);
    }
}


/*10ms cycle*/
static void CyclicTask_10ms(void *argument)
{
    if(g_tasks->task10ms.init != NULL)
    {
        g_tasks->task10ms.init();
    }
    for(;;)
    {
        if(g_tasks->task10ms.run != NULL)
        {
            g_tasks->task10ms.run();
        }
        osDelay(10);
    }
}


/*50ms cycle*/
static void CyclicTask_50ms(void *argument)
{
    if(g_tasks->task50ms.init != NULL)
    {
        g_tasks->task50ms.init();
    }
    for(;;)
    {
        if(g_tasks->task50ms.run != NULL)
        {
            g_tasks->task50ms.run();
        }
        osDelay(50);
    }
}


/*100ms cycle*/
static void CyclicTask_100ms(void *argument)
{
    if(g_tasks->task100ms.init != NULL)
    {
        g_tasks->task100ms.init();
    }
    for(;;)
    {
        if(g_tasks->task100ms.run != NULL)
        {
            g_tasks->task100ms.run();
        }
        osDelay(100);
    }
}

/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: app_task.c
 * Author: Ethan_z
 * CreateDate: 2026-07-11 14:50:08
 * Description: 
 *-----------------------------------------------------------------------------
 */

 /* Includes ------------------------------------------------------------------*/
#include "app_task.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ext_flash.h"
#include "uds_did.h"
#include "uds_sec.h"
#include "image_info.h"    /*g_appRunningSlot: the A/B runtime line*/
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
volatile uint32_t g_1ms_cnt;
volatile uint32_t g_5ms_cnt;
volatile uint32_t g_10ms_cnt;
volatile uint32_t g_oled_50ms_cnt;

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
/* Definitions for OLEDTask_50ms */
osThreadId_t OLEDTask_50msHandle;
__attribute__((section(".bss_sram_l")))
uint32_t OLEDTask_50msBuffer[ 512 ];
osStaticThreadDef_t OLEDTask_50msControlBlock;
const osThreadAttr_t OLEDTask_50ms_attributes = {
  .name = "OLEDTask_50ms",
  .cb_mem = &OLEDTask_50msControlBlock,
  .cb_size = sizeof(OLEDTask_50msControlBlock),
  .stack_mem = &OLEDTask_50msBuffer[0],
  .stack_size = sizeof(OLEDTask_50msBuffer),
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for CyclicTask_J1939 */
osThreadId_t CyclicTask_J1939Handle;
__attribute__((section(".bss_sram_l")))
uint32_t CyclicTask_J1939Buffer[ 512 ];
osStaticThreadDef_t CyclicTask_J1939ControlBlock;
const osThreadAttr_t CyclicTask_J1939_attributes = {
  .name = "CyclicTask_J1939",
  .cb_mem = &CyclicTask_J1939ControlBlock,
  .cb_size = sizeof(CyclicTask_J1939ControlBlock),
  .stack_mem = &CyclicTask_J1939Buffer[0],
  .stack_size = sizeof(CyclicTask_J1939Buffer),
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */

  /* creation of CyclicTask_1ms */
  CyclicTask_1msHandle = osThreadNew(RTOS_CyclicTask_1ms, NULL, &CyclicTask_1ms_attributes);

  /* creation of CyclicTask_5ms */
  CyclicTask_5msHandle = osThreadNew(RTOS_CyclicTask_5ms, NULL, &CyclicTask_5ms_attributes);

  /* creation of CyclicTask_10ms */
  CyclicTask_10msHandle = osThreadNew(RTOS_CyclicTask_10ms, NULL, &CyclicTask_10ms_attributes);

  /* creation of OLEDTask_50ms */
  OLEDTask_50msHandle = osThreadNew(RTOS_OLEDTask_50ms, NULL, &OLEDTask_50ms_attributes);

  /* creation of CyclicTask_J1939 */
  CyclicTask_J1939Handle = osThreadNew(RTOS_CyclicTask_J1939, NULL, &CyclicTask_J1939_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}



void RTOS_CyclicTask_1ms(void *argument)
{

    for(;;)
    {
        g_1ms_cnt++;
        osDelay(1);
    }
}


void RTOS_CyclicTask_5ms(void *argument)
{
    Flex_CanRxQueueInit();
    /*DID services (22/2E) live in the App (uds_did.c): restore the writable
    DID values from the W25Q64 record and register the handlers, before the
    first request can be answered*/
    UdsDid_Init();
    /*Security Access (27 01/02) algorithm: arms the 10 02 handover gate*/
    UdsSec_Init();
    /*App role: default/programming/extended sessions. 10 02 out of the
    extended session resets into Boot (no response, Boot announces the
    50 02 after restart), see Boot_Handshake.h*/
    Uds_Init(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    for(;;)
    {
        Uds_MainFunction();
        /*DID persist job: runs in this same task so UDS/CanTp state stays
        single-context; the erase wait yields 1ms per poll, lower-priority
        tasks keep running; the pending 2E gets its final response here*/
        UdsDid_MainFunction();
        g_5ms_cnt++;
        osDelay(5);
    }
}


void RTOS_CyclicTask_10ms(void *argument)
{
    for(;;)
    {
        Hal_test();
        Flex_CanTransmit();

        /*W25Qxx SPI flash r/w validation on sector 1 (0x00010000):
        set gW25qTestMode = 1 (erase+write) or 2 (read+verify) from the
        debugger; idle when the variable is 0*/
        W25qxx_Test_MainFunction();

        g_10ms_cnt++;
        osDelay(10);
    }
}


void RTOS_OLEDTask_50ms(void *argument)
{
    /*runtime line shows the A/B slot this image runs from: the Boot wrote
    the activated slot into the SRAM handshake before the jump, main()
    consumed it into g_appRunningSlot before the RTOS started
    (App/src/image_info.c, Common/AppSlots.h)*/
    char runLine[11] = "RUN:? slot";

    if(g_appRunningSlot <= 1U)
    {
        runLine[4] = (char)('A' + g_appRunningSlot);
    }
    osDelay(50);
    oled_init();
    osDelay(50);
    oled_show_string(0,0,(uint8_t*)"S32K144_QSAR",16,0);
    oled_show_string(0,3,(uint8_t*)"Communicating...",16,0);
    oled_show_string(0,6,(uint8_t*)runLine,16,0);
    // if (W25QXX_ReadID() == W25Q64)
    // {
    //   oled_show_string(0,6,(uint8_t*)"W25Q64 used",16,0);
    // }

    for(;;)
    {
        g_oled_50ms_cnt++;
        osDelay(50);
    }
}

/*Dedicated task: the J1939 TP BAM pacing blocks 100ms inside the library,
so it must not share a task with UDS or the cyclic CAN test frames*/
void RTOS_CyclicTask_J1939(void *argument)
{
    J1939_Stack_Init();
    for(;;)
    {
        J1939_Stack_MainFunction();
        osDelay(10);
    }
}
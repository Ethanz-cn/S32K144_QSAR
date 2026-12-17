/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App
 * FileName: app_cycle.c
 * Author: Ethan_z
 * CreateDate: 2026-12-17
 * Description: ASW scheduling entry points (ex App/src/app_task.c task
 *              bodies): business init/run functions the Rtos/CyclicTasks
 *              skeleton calls via the RTOS_CyclicTasks table. The J1939
 *              stack (App/Integration) is serviced from the 10ms entry.
 *-----------------------------------------------------------------------------
 */

/* Includes ------------------------------------------------------------------*/
#include "app_cycle.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "api.h"           /*Middleware facade: Hal/Flex_Can(Cal)/Uds(Csl)/oled*/
#include "J1939_Stack.h"   /*App/Integration: J1939 stack glue (CAN1)*/
#include "cmsis_os.h"      /*osDelay: display power-up pacing in the 50ms init*/
#include "ext_flash.h"     /*W25qxx_Test_MainFunction + gW25qTestMode harness*/
#include "uds_did.h"
#include "uds_sec.h"
#include "image_info.h"    /*g_appRunningSlot: the A/B runtime line*/
/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/*per-cycle heartbeat counters (debugger watch variables; g_1ms_cnt doubles
as the Security Access seed source, uds_sec.c)*/
volatile uint32_t g_1ms_cnt;
volatile uint32_t g_5ms_cnt;
volatile uint32_t g_10ms_cnt;
volatile uint32_t g_50ms_cnt;
volatile uint32_t g_100ms_cnt;
/* USER CODE END Variables */

/*1ms cycle heartbeat*/
void App_Task_1ms_Run(void)
{
    g_1ms_cnt++;
}

/*ASW comm init: runs once in the 5ms cycle, before the first UDS request
can be answered*/
void App_Task_5ms_Init(void)
{
    Flex_CanRxQueueInit();
    /*DID services (22/2E) live in the App (uds_did.c): restore the writable
    DID values from the W25Q64 record and register the handlers*/
    UdsDid_Init();
    /*Security Access (27 01/02) algorithm: arms the 10 02 handover gate*/
    UdsSec_Init();
    /*App role: default/programming/extended sessions. 10 02 out of the
    extended session resets into Boot (no response, Boot announces the
    50 02 after restart), see Boot_Handshake.h*/
    Uds_Init(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
}

/*ASW comm cycle: BSW service scheduling (Uds_MainFunction) plus the DID
persist job, single-context so UDS/CanTp state stays consistent; the erase
wait yields 1ms per poll (osDelay in ext_flash.c), lower-priority tasks
keep running; the pending 2E gets its final response here*/
void App_Task_5ms_Run(void)
{
    Uds_MainFunction();
    UdsDid_MainFunction();
    g_5ms_cnt++;
}

/*10ms cycle init: claims the J1939 address and asks the other ECUs for
their names (App/Integration/J1939_Stack.c, bound to CAN1)*/
void App_Task_10ms_Init(void)
{
    J1939_Stack_Init();
}

/*10ms cycle: cyclic CAN work + J1939 stack service. The J1939 library
blocks this task up to ~100ms during TP BAM sessions (osDelay inside the
library pacing), so the CAN test frames briefly stall then - accepted
trade-off, see Rtos/CyclicTasks/cyclic_tasks.c*/
void App_Task_10ms_Run(void)
{
    Hal_test();
    Flex_CanTransmit();

    /*W25Qxx SPI flash r/w validation on sector 1 (0x00010000):
    set gW25qTestMode = 1 (erase+write) or 2 (read+verify) from the
    debugger; idle when the variable is 0*/
    W25qxx_Test_MainFunction();

    /*stack service: J1939_Stack_MainFunction drains the rx queue internally
    (one Listen call per frame until empty)*/
    J1939_Stack_MainFunction();

    g_10ms_cnt++;
}

/*50ms cycle first frame: the two 50ms paddings keep the original display
power-up pacing (yielding waits live in the App, see also ext_flash.c)*/
void App_Task_50ms_Init(void)
{
    osDelay(50);
    /*runtime line shows the A/B slot this image runs from: the Boot wrote
    the activated slot into the SRAM handshake before the jump, main()
    consumed it into g_appRunningSlot before the RTOS started
    (App/src/image_info.c, Common/AppSlots.h)*/
    char runLine[11] = "RUN:? slot";

    if(g_appRunningSlot <= 1U)
    {
        runLine[4] = (char)('A' + g_appRunningSlot);
    }
    oled_init();
    oled_show_string(0,0,(uint8_t*)"S32K144_QSAR",16,0);
    oled_show_string(0,3,(uint8_t*)"Communicating...",16,0);
    oled_show_string(0,6,(uint8_t*)runLine,16,0);
    osDelay(50);
    // if (W25QXX_ReadID() == W25Q64)
    // {
    //   oled_show_string(0,6,(uint8_t*)"W25Q64 used",16,0);
    // }
}

/*50ms cycle heartbeat*/
void App_Task_50ms_Run(void)
{
    g_50ms_cnt++;
}

/*100ms cycle heartbeat*/
void App_Task_100ms_Run(void)
{
    g_100ms_cnt++;
}

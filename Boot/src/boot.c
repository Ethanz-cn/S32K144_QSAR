/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Boot entry: validate the application image and jump.
 *              Runs bare-metal on the reset-default clock; the App
 *              re-initializes clocks/peripherals itself.
 *-----------------------------------------------------------------------------
 */

#include "boot.h"
#include "Boot_Handshake.h"
#include "boot_mcal.h"
#include "Fls_Test.h"
#include "oled.h"
#include "S32K144.h"

/*App image base, see Documents/Memory_Map.md: vector table at 0x10000,
valid code range ends at 0x80000 (Fls test area excluded from code)*/
#define BOOT_APP_BASE        (0x00010000UL)
#define BOOT_APP_END         (0x00080000UL)
#define BOOT_SRAM_BASE       (0x1FFF8000UL)
#define BOOT_SRAM_END        (0x20007000UL)

typedef void (*Boot_AppEntryType)(void);

/*Core intrinsics via inline asm (project style, see Stub_SchM.c):
the platform headers expose S32_SCB->VTOR but no CMSIS core functions*/
static inline void Boot_DisableIrq(void)
{
    __asm volatile ("cpsid i" ::: "memory");
}

static inline void Boot_SetMSP(uint32_t topOfStack)
{
    __asm volatile ("msr msp, %0" :: "r" (topOfStack) : "memory");
}

/*Jump to the application: SP and reset vector live at the first 8 bytes of
the image. Refuses to jump on a blank/corrupted image so the ECU stays in
boot instead of crashing*/
void Boot_JumpToApp(void)
{
    uint32_t appSp = *(volatile uint32_t*)BOOT_APP_BASE;
    uint32_t appPc = *(volatile uint32_t*)(BOOT_APP_BASE + 4U);

    /*SP must point into SRAM, PC must be a thumb address inside the app
    region (bit0 set)*/
    if((appSp < BOOT_SRAM_BASE) || (appSp >= BOOT_SRAM_END) ||
       (appPc < BOOT_APP_BASE) || (appPc >= BOOT_APP_END) ||
       ((appPc & 0x1UL) == 0UL))
    {
        /*No valid application: return to main, which stays in the
        flashing session - that is how a blank ECU gets programmed*/
        return;
    }

    Boot_DisableIrq();
    S32_SCB->VTOR = BOOT_APP_BASE;
    Boot_SetMSP(appSp);
    ((Boot_AppEntryType)appPc)();

    /*never reached*/
    for(;;)
    {
        /*wait*/
    }
}

int main(void)
{
    /*Core clock + pins + CAN0 + Gpt + I2c from the Boot-owned MCAL slice*/
    Boot_InitMcal();

    /*OLED status screen (I2c SSD1306); the App re-initializes it after
    the jump, the last frame simply persists until then*/
    oled_init();
    oled_show_string(0, 0, (uint8_t *)"S32K144 BOOT", 16, 0);

    /*No valid handshake magic: normal power-on, hands control to the App
    if a valid image is present. (When the UDS flashing session exists,
    App sets the magic+command and resets; Boot then stays here instead
    of jumping. A blank/corrupted App also falls through to flashing -
    that is how a blank ECU gets programmed.)*/
    // if(BOOT_HANDSHAKE->magic != BOOT_HANDSHAKE_MAGIC)
    // {
    //     oled_show_string(0, 3, (uint8_t *)"Jump to App...", 16, 0);
    //     Boot_JumpToApp();   /*returns only when no valid App was found*/
    // }

    oled_show_string(0, 3, (uint8_t *)"Flash mode    ", 16, 0);

    /*UDS flashing session: the shared CanIf/CanTp/Uds services run on
    CAN0 (7e0/7e8). Uds_MainFunction must execute at its configured 5ms
    cadence (UDS_MAIN_FUNCTION_PERIOD_MS), so the loop polls the Gpt 5ms
    tick (LPIT0 ISR -> Gpt_Notification) and calls it once per tick. The
    34/36/37 download services plug into the same Uds module later. The
    handshake block is consumed and cleared by Boot at session end*/
    Flex_CanRxQueueInit();
    Uds_Init();

    {
        uint32_t lastTick = gBootTick5ms;

        for(;;)
        {
            if(gBootTick5ms != lastTick)
            {
                lastTick = gBootTick5ms;
                Uds_MainFunction();
            }

            /*MCAL Fls validation (see Fls_Test.h): the Boot erases/programs
            the App region (0x10000-0x7BFFF) exactly like the real flashing
            session will. Set gFlsTestMode = 1 (erase App + blank verify,
            blocks this loop for several seconds), 2 (read) or 3 (erase
            sector + write + read back) from the debugger; idle when 0*/
            Fls_Test_MainFunction();
        }
    }
}

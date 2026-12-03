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
        /*No valid application: park here, the UDS flashing phase will
        take over from this loop in a later step*/
        for(;;)
        {
            /*wait*/
        }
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

    /*No valid handshake magic: normal power-on, hands control to the App.
    (When the UDS flashing session exists, App sets the magic+command and
    resets; Boot then stays here instead of jumping.)*/
    if(BOOT_HANDSHAKE->magic != BOOT_HANDSHAKE_MAGIC)
    {
        oled_show_string(0, 3, (uint8_t *)"Jump to App...", 16, 0);
        Boot_JumpToApp();
    }

    oled_show_string(0, 3, (uint8_t *)"Flash mode    ", 16, 0);

    /*Flashing session placeholder: UDS 34/36/37 server comes here in the
    next phase. Handshake is consumed and cleared by Boot at session end.*/
    for(;;)
    {
        /*wait*/
    }
}

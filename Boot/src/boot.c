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
#include "boot_security.h"
#include "Fl.h"
#include "Crc32.h"
#include "AppImageInfo.h"
#include "Dio.h"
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

/*App image validity (Common/AppImageInfo.h): metadata magic/version and
the whole-image CRC the build patched into the info block. The SP/PC sanity
checks in Boot_JumpToApp remain the final gate at the jump itself. A whole
432KB CRC over the table-driven Crc32 costs well under 100ms - cheap enough
to run on every reset, which also self-heals a stale "valid" flag (there is
no persistent flag at all: metadata or nothing).*/
boolean Boot_IsAppValid(void)
{
    const AppImageInfoType* meta = (const AppImageInfoType*)APP_IMAGE_INFO_ADDR;
    uint32 state;
    uint32 imageCrc;

    if((meta->magic != APP_IMAGE_MAGIC) ||
       (meta->version != APP_IMAGE_VERSION) ||
       (meta->imageEnd != APP_IMAGE_INFO_ADDR))
    {
        return FALSE;
    }

    Crc32_Init(&state);
    Crc32_Update(&state, (const uint8*)APP_IMAGE_BASE,
                 (APP_IMAGE_INFO_ADDR - APP_IMAGE_BASE));
    imageCrc = Crc32_Final(&state);
    return (boolean)((imageCrc == meta->crc32) ? TRUE : FALSE);
}

/*Jump to the application: SP and reset vector live at the first 8 bytes of
the image. Refuses to jump on a blank/corrupted image so the ECU stays in
boot instead of crashing. Before the handover everything Boot_InitMcal
armed is quiesced (Boot_QuiesceMcal, see boot_mcal.c): the App runs cpsie i
long before its own clock/Gpt/Can init, and a live boot interrupt landing
in that window faults in the App's uninitialized drivers*/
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

    Boot_QuiesceMcal();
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
    uint8 udsSession = UDS_SESSION_DEFAULT;
    boolean suppressResponse = FALSE;
    boolean flashingHandover = FALSE;
    boolean flashingMode = FALSE;

    /*Core clock + pins + CAN0 + Gpt + I2c from the Boot-owned MCAL slice*/
    Boot_InitMcal();

    /*No valid flashing handover in the handshake block: normal power-on,
    hands control to the App if a valid image is present. The App answers
    an accepted 10 02 by writing magic+cmd and resetting (with no response
    of its own), Boot then stays here instead of jumping. A blank/corrupted
    App also falls through to flashing - that is how a blank ECU gets
    programmed (default session, no unsolicited response on the bus).
    Handshake check runs BEFORE any OLED traffic: the OLED driver issues a
    separate 2-byte I2c transaction per command/data byte, so oled_init()
    plus the strings cost seconds at the configured bus speed. Only the
    normal jump path pays that (display up, then jump) - the flashing
    paths skip the OLED entirely and indicate on the four user LEDs,
    because a flashing session must be bus-responsive right away*/
    if((BOOT_HANDSHAKE->magic != BOOT_HANDSHAKE_MAGIC) ||
       (BOOT_HANDSHAKE->cmd != BOOT_CMD_ENTER_FLASHING))
    {
        if(Boot_IsAppValid() == TRUE)
        {
            oled_init();
            oled_show_string(0, 0, (uint8_t *)"S32K144 BOOT", 16, 0);
            oled_show_string(0, 3, (uint8_t *)"Jump to App...", 16, 0);
            Boot_JumpToApp();   /*returns only when the image fails SP/PC*/
        }
        /*blank or corrupted image (or a failed CRC): stay here and offer
        the flashing session - that is how a blank ECU gets programmed and
        how a broken download self-recovers*/
    }
    else
    {
        /*Flashing handover from the App: param0 carries the raw 10 xx
        subfunction byte - low 7 bits = requested session, bit7 = suppress
        bit. The block is consumed right away so the hard reset at
        flashing end (11 01) finds a clear handshake and jumps to the new
        App instead of re-entering flash mode*/
        udsSession = (uint8)(BOOT_HANDSHAKE->param0 & 0x7FUL);
        suppressResponse = ((BOOT_HANDSHAKE->param0 & 0x80UL) != 0UL);
        BOOT_HANDSHAKE->magic = 0UL;
        BOOT_HANDSHAKE->cmd = 0UL;
        BOOT_HANDSHAKE->param0 = 0UL;
        BOOT_HANDSHAKE->param1 = 0UL;
        flashingHandover = TRUE;
    }

    /*every path reaching this line is a flashing session (the valid-App
    path jumped and never returns): the four user LEDs toggle in the main
    loop instead of the OLED - a flashing session must be bus-responsive
    right away, and the OLED costs seconds on the slow I2c*/
    flashingMode = TRUE;

    /*UDS flashing session: the shared CanIf/CanTp/Uds services run on
    CAN0 (7e0/7e8). Uds_MainFunction must execute at its configured 5ms
    cadence (UDS_MAIN_FUNCTION_PERIOD_MS), so the loop polls the Gpt 5ms
    tick (LPIT0 ISR -> Gpt_Notification) and calls it once per tick. The
    34/36/37 download services plug into the same Uds module later.
    Uds_Init restores the requested session (invalid -> default) with
    the P3 timer armed; only an App handover announces the 50 02 the
    App deferred to this image, and only when not suppressed. One direct
    Uds_MainFunction pass flushes the queued frame onto the bus right
    here - the main loop starts on the very next line*/
    Flex_CanRxQueueInit();
    Uds_Init(UDS_ROLE_BOOT, udsSession);
    if((flashingHandover == TRUE) && (suppressResponse == FALSE))
    {
        Uds_AnnounceSession(Uds_GetSession());
    }
    Uds_MainFunction();

    /*this image carries NO flash backend: the session starts unbound and
    the tester arms it by downloading the RAM flash driver (0x34/0x36/0x37
    to FLASH_DRIVER_BASE, Common/FlashDriverInfo.h), checksumming (0x0202)
    and starting it (0xFF02). Until then erase/transfer answer NRC 0x22*/
    Fl_BindDriver(NULL_PTR);
    Fl_InitSession();   /*download state machine + pending-cancel hook*/
    /*the generic Uds layer dispatches 31/34/36/37 through registered
    handlers: this image owns the flashing services, the App registers
    nothing and answers them with NRC 0x11*/
    {
        const Uds_ServiceHandlerType flashingHandlers[4U] =
        {
            Fl_ProcessRoutineControl,
            Fl_ProcessRequestDownload,
            Fl_ProcessTransferData,
            Fl_ProcessExitTransfer
        };
        Uds_SetFlashingHandlers(flashingHandlers);
    }
    /*Security Access (27 03/04) algorithm: arms the flashing-services gate
    (31/34/36/37 answer NRC 0x33 until this session is unlocked). The App's
    unlock died with the reset - per-session security state, the tester
    re-authenticates here before erasing/downloading*/
    BootSec_Init();

    {
        uint32_t lastTick = gBootTick5ms;

        for(;;)
        {
            /*pump the download jobs every pass (driver write/erase and the
            chunked CRC verifications deliver the pending responses) - the
            tick-gated Uds_MainFunction below keeps the CanTp 5ms cadence*/
            Fl_MainFunction();

            if(gBootTick5ms != lastTick)
            {
                lastTick = gBootTick5ms;
                Uds_MainFunction();
                /*flashing-mode indicator: chase pattern on the four user
                LEDs (Dio channels MCU_LED_1..4) - exactly one lit per step,
                rotating LED1 -> LED2 -> LED3 -> LED4 on a 250ms cadence*/
                if((flashingMode == TRUE) && ((lastTick % 50U) == 0U))
                {
                    static uint8 ledStep = 0U;
                    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_1,
                                     ((ledStep == 0U) ? STD_ON : STD_OFF));
                    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_2,
                                     ((ledStep == 1U) ? STD_ON : STD_OFF));
                    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_3,
                                     ((ledStep == 2U) ? STD_ON : STD_OFF));
                    Dio_WriteChannel(DioConf_DioChannel_MCU_LED_4,
                                     ((ledStep == 3U) ? STD_ON : STD_OFF));
                    ledStep = (uint8)((ledStep + 1U) % 4U);
                }
            }
        }
    }
}

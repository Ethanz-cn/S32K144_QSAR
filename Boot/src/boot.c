/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: boot.c
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Boot entry: pick one of the two A/B App slots (journal
 *              record first, buildTime fallback, whole-image CRC gate,
 *              one switch-slot retry), write the activation slot into the
 *              SRAM handshake and jump. The whole reset path is READ-ONLY:
 *              the only status-sector writer is the flashing session
 *              (Fl.c, 0xFF01 commit), so a reset can never damage the
 *              activation state. Runs bare-metal on the reset-default
 *              clock; the App re-initializes clocks/peripherals itself.
 *-----------------------------------------------------------------------------
 */

#include "boot.h"
#include "Boot_Handshake.h"
#include "boot_mcal.h"
#include "boot_security.h"
#include "Fl.h"
#include "AppImageInfo.h"
#include "AppSlots.h"
#include "Crc32.h"
#include "Dio.h"
#include "oled.h"
#include "S32K144.h"

/*SRAM sanity window for the App stack pointer (whole SRAM, both banks)*/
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

/*Whole-image CRC of one slot: [slotBase, slotInfoAddr) against the crc32
the build patched into the info block. A whole 216KB CRC over the
table-driven Crc32 costs well under 100ms - cheap enough to run on every
reset for up to two slots, which also self-heals any stale state (there is
no persistent valid flag: metadata + CRC or nothing).*/
boolean Boot_IsAppValid(uint8 slot)
{
    const AppImageInfoType* meta = AppSlots_Meta(slot);
    uint32 state;
    uint32 imageCrc;

    if((slot >= APP_SLOT_COUNT) || (AppSlots_MetaValid(slot) == FALSE))
    {
        return FALSE;
    }

    Crc32_Init(&state);
    Crc32_Update(&state, (const uint8*)gAppSlots[slot].base,
                 (AppSlots_MetaPhys(slot) - gAppSlots[slot].base));
    imageCrc = Crc32_Final(&state);
    return (boolean)((imageCrc == meta->crc32) ? TRUE : FALSE);
}

/*Slot choice when the activation journal is unusable or names a dead slot:
the metadata-valid slot with the LARGER buildTime (patch_crc stamps the git
HEAD epoch into every image); a tie prefers slot A so two builds of the
same commit still start deterministically. APP_SLOT_NONE when both slots
are blank/garbage - the board stays in the flashing session.*/
static uint8 Boot_NewestMetaSlot(void)
{
    boolean validA = AppSlots_MetaValid(APP_SLOT_A);
    boolean validB = AppSlots_MetaValid(APP_SLOT_B);

    if((validA == TRUE) && (validB == FALSE))
    {
        return APP_SLOT_A;
    }
    if((validA == FALSE) && (validB == TRUE))
    {
        return APP_SLOT_B;
    }
    if(validA == FALSE)
    {
        return APP_SLOT_NONE;
    }
    return ((AppSlots_Meta(APP_SLOT_A)->buildTime >=
             AppSlots_Meta(APP_SLOT_B)->buildTime) ? APP_SLOT_A : APP_SLOT_B);
}

/*Reset decision (read-only, Common/AppSlots.h journal):
  1. journal valid AND its active slot's metadata valid -> that slot
  2. else the newest metadata-valid slot by buildTime (tie -> A)
  3. whole-image CRC; on failure retry ONCE with the other slot (rollback
     to the previous version), then give up into the flashing session*/
static boolean Boot_SelectBootSlot(uint8* slotOut)
{
    AppSlots_JournalType journal;
    uint8 candidate;
    uint8 other;

    AppSlots_JournalRead(&journal);
    if((journal.hasActive == TRUE) &&
       (AppSlots_MetaValid(journal.active) == TRUE))
    {
        candidate = journal.active;
    }
    else
    {
        candidate = Boot_NewestMetaSlot();
    }

    if(candidate == APP_SLOT_NONE)
    {
        return FALSE;
    }
    if(Boot_IsAppValid(candidate) == TRUE)
    {
        *slotOut = candidate;
        return TRUE;
    }

    /*switch-slot retry: the journal-active (or newest) image failed its
    CRC - the other slot is the only remaining rollback candidate*/
    other = (uint8)(candidate ^ 1U);
    if((AppSlots_MetaValid(other) == TRUE) && (Boot_IsAppValid(other) == TRUE))
    {
        *slotOut = other;
        return TRUE;
    }
    return FALSE;
}

/*Jump to the application of the given slot: SP and reset vector live at the
first 8 bytes of the slot. Refuses to jump on a blank/corrupted image so the
ECU stays in boot instead of crashing. Before the handover everything
Boot_InitMcal armed is quiesced (Boot_QuiesceMcal, see boot_mcal.c): the App
runs cpsie i long before its own clock/Gpt/Can init, and a live boot
interrupt landing in that window faults in the App's uninitialized drivers.
The activated slot index goes into the handshake block (BOOT_CMD_JUMP_TO_APP,
param0 = slot) right before the jump - the App consumes it for its runtime
"RUN:A/B" display (App/src/image_info.c).*/
void Boot_JumpToApp(uint8 slot)
{
    uint32_t appBase = gAppSlots[slot].base;
    uint32_t appEnd = gAppSlots[slot].end;
    uint32_t appSp = *(volatile uint32_t*)appBase;
    uint32_t appPc = *(volatile uint32_t*)(appBase + 4U);

    /*SP must point into SRAM, PC must be a thumb address inside THIS
    slot's region (bit0 set)*/
    if((slot >= APP_SLOT_COUNT) ||
       (appSp < BOOT_SRAM_BASE) || (appSp >= BOOT_SRAM_END) ||
       (appPc < appBase) || (appPc >= appEnd) ||
       ((appPc & 0x1UL) == 0UL))
    {
        /*No valid application: return to main, which stays in the
        flashing session - that is how a blank ECU gets programmed*/
        return;
    }

    BOOT_HANDSHAKE->magic = BOOT_HANDSHAKE_MAGIC;
    BOOT_HANDSHAKE->cmd = BOOT_CMD_JUMP_TO_APP;
    BOOT_HANDSHAKE->param0 = (uint32_t)slot;
    BOOT_HANDSHAKE->param1 = 0UL;

    Boot_QuiesceMcal();
    Boot_DisableIrq();
    S32_SCB->VTOR = appBase;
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
    uint8 bootSlot = APP_SLOT_NONE;

    /*Core clock + pins + CAN0 + Gpt + I2c from the Boot-owned MCAL slice*/
    Boot_InitMcal();

    /*No valid flashing handover in the handshake block: normal power-on,
    pick a slot and jump if one validates. The App answers an accepted
    10 02 by writing magic+cmd and resetting (with no response of its own),
    Boot then stays here instead of jumping. A blank/corrupted pair of
    slots also falls through to flashing - that is how a blank ECU gets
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
        if(Boot_SelectBootSlot(&bootSlot) == TRUE)
        {
            oled_init();
            oled_show_string(0, 0, (uint8_t *)"S32K144 BOOT", 16, 0);
            oled_show_string(0, 3, (uint8_t *)"Jump to App...", 16, 0);
            Boot_JumpToApp(bootSlot);   /*returns only when SP/PC refuse*/
        }
        /*no bootable slot (blank, metadata-invalid, or both CRCs failed):
        stay here and offer the flashing session - that is how a blank ECU
        gets programmed and how a broken download self-recovers*/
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

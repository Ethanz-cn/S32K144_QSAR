/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: Boot_Handshake.h
 * Author: Ethan_z
 * CreateDate: 2026-12-03
 * Description: Boot<->App handshake contract, fixed noinit RAM block
 *-----------------------------------------------------------------------------
 */

#ifndef BOOT_HANDSHAKE_H
#define BOOT_HANDSHAKE_H

#include "typedefs.h"

/*Fixed location: top 32 bytes of SRAM_U. Both linker scripts reserve it
(NOLOAD) and clamp the stack below, so soft resets keep the content.
The guard lets the host test suite redirect the block into process memory
(-DBOOT_HANDSHAKE_ADDR=...), see tests/ */
#ifndef BOOT_HANDSHAKE_ADDR
#define BOOT_HANDSHAKE_ADDR   (0x20006FE0UL)
#endif

#define BOOT_HANDSHAKE_MAGIC  (0x42464C53UL)  /*"BFLS"*/

typedef enum
{
    BOOT_CMD_NONE = 0U,
    BOOT_CMD_ENTER_FLASHING = 1U,  /*App requests reset-into-boot flashing*/
    BOOT_CMD_JUMP_TO_APP = 2U      /*Boot announces the jump: param0 carries
                                   the activated slot index (A/B) for the
                                   App runtime display - written right
                                   before Boot_JumpToApp, consumed by the
                                   App at startup (see image_info.c)*/
} Boot_CmdType;

typedef struct
{
    volatile uint32_t magic;
    volatile uint32_t cmd;
    volatile uint32_t param0;
    volatile uint32_t param1;
} Boot_HandshakeType;

#define BOOT_HANDSHAKE  ((Boot_HandshakeType*)BOOT_HANDSHAKE_ADDR)

#endif

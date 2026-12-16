/*
** ###################################################################
**     Processor:           S32K144 with 64 KB SRAM
**     Compiler:            GNU C Compiler
**
**     Abstract:
**         Linker file for the GNU C Compiler - APPLICATION image,
**         SLOT B (thin shell: MEMORY + the slot's info-block address,
**         the section layout lives in app_sections.ld, INCLUDEd below).
**
**     Memory map (see Documents/Memory_Map.md, Common/AppSlots.h):
**         Boot            0x00000000 - 0x0000FFFF  (64KB, reserved)
**         Slot A          0x00010000 - 0x00045FFF  (216KB, twin image)
**         Slot B          0x00046000 - 0x0007BFFF  (216KB, this image,
**                          54 sectors of 4KB)
**         Fls test area   0x0007C000 - 0x0007EFFF  (12KB, via Fls only)
**         Status sector   0x0007F000 - 0x0007FFFF  (4KB, A/B journal)
**
**     Copyright (c) 2015-2016 Freescale Semiconductor, Inc.
**     Copyright 2017-2018 NXP
**     All rights reserved.
**
** ###################################################################
*/

/* Slot B AppImageInfo block address (last 32 bytes of the slot),
   mirrors Common/AppSlots.h - patch_crc.py --slot b writes the
   per-slot metadata here post-build */
APP_IMAGE_INFO_ADDR = 0x0007BFE0;

/* Specify the memory areas */
MEMORY
{
  /* Flash: slot B */
  m_interrupts          (RX)  : ORIGIN = 0x00046000, LENGTH = 0x00000400
  m_flash_config        (RX)  : ORIGIN = 0x00046400, LENGTH = 0x00000010
  m_text                (RX)  : ORIGIN = 0x00046410, LENGTH = 0x00035BF0

  /* SRAM_L */
  m_data                (RW)  : ORIGIN = 0x1FFF8000, LENGTH = 0x00008000

  /* SRAM_U */
  m_data_2              (RW)  : ORIGIN = 0x20000000, LENGTH = 0x00007000
}

INCLUDE app_sections.ld

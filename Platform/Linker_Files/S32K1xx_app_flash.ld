/*
** ###################################################################
**     Processor:           S32K144 with 64 KB SRAM
**     Compiler:            GNU C Compiler
**
**     Abstract:
**         Linker file for the GNU C Compiler - APPLICATION image
**
**     Memory map (see Documents/Memory_Map.md):
**         Boot            0x00000000 - 0x0000FFFF  (64KB, reserved)
**         Application     0x00010000 - 0x0007BFFF  (432KB, this image)
**         Fls test area   0x0007C000 - 0x0007FFFF  (16KB, via Fls only)
**
**     Copyright (c) 2015-2016 Freescale Semiconductor, Inc.
**     Copyright 2017-2018 NXP
**     All rights reserved.
**
** ###################################################################
*/

/* Entry Point */
ENTRY(Reset_Handler)

HEAP_SIZE  = DEFINED(__heap_size__)  ? __heap_size__  : 0x00000400;
STACK_SIZE = DEFINED(__stack_size__) ? __stack_size__ : 0x00001000;

/* If symbol __flash_vector_table__=1 is defined at link time
 * the interrupt vector will not be copied to RAM.
 * Warning: Using the interrupt vector from Flash will not allow
 * INT_SYS_InstallHandler because the section is Read Only.
 */
M_VECTOR_RAM_SIZE = DEFINED(__flash_vector_table__) ? 0x0 : 0x0400;

/* Specify the memory areas */
MEMORY
{
  /* Flash */
  m_interrupts          (RX)  : ORIGIN = 0x00010000, LENGTH = 0x00000400
  m_flash_config        (RX)  : ORIGIN = 0x00010400, LENGTH = 0x00000010
  m_text                (RX)  : ORIGIN = 0x00010410, LENGTH = 0x0006BBF0

  /* SRAM_L */
  m_data                (RW)  : ORIGIN = 0x1FFF8000, LENGTH = 0x00008000

  /* SRAM_U */
  m_data_2              (RW)  : ORIGIN = 0x20000000, LENGTH = 0x00007000
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into internal flash */
  .interrupts :
  {
    __VECTOR_TABLE = .;
    __interrupts_start__ = .;
    . = ALIGN(4);
    KEEP(*(.isr_vector))     /* Startup code */
    __interrupts_end__ = .;
    . = ALIGN(4);
  } > m_interrupts

  .flash_config :
  {
    . = ALIGN(4);
    KEEP(*(.FlashConfig))    /* Flash Configuration Field (FCF) */
    . = ALIGN(4);
  } > m_flash_config

  /* The program code and other data goes into internal flash */
  .text :
  {
    . = ALIGN(4);
    *(.text)                 /* .text sections (code) */
    *(.text*)                /* .text* sections (code) */
    *(.rodata)               /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)              /* .rodata* sections (constants, strings, etc.) */
    *(.init)                 /* section used in crti.o files */
    *(.fini)                 /* section used in crti.o files */
    *(.eh_frame)             /* section used in crtbegin.o files */
    . = ALIGN(4);
  } > m_text

  /* Section used by the libgcc.a library for fvp4 */
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } > m_text

  /* NXP Fls access code (Fls_Flash_AccessCode, section .acfls_code_rom):
     stored in FLASH. Fls_LoadAc (FlsAcLoadOnJobStart=TRUE) copies it to the
     SRAM_U addresses configured via FlsAcErase/FlsAcWrite at every job
     start, so erase/program never execute from the busy flash bank. */
  .acfls_code_rom ALIGN(4) :
  {
    KEEP(*(.acfls_code_rom))
    . = ALIGN(4);
  } > m_text
  Fls_ACEraseRomStart = ADDR(.acfls_code_rom);
  Fls_ACEraseSize = SIZEOF(.acfls_code_rom);
  Fls_ACWriteRomStart = Fls_ACEraseRomStart;
  Fls_ACWriteSize = Fls_ACEraseSize;

  __etext = .;    /* Define a global symbol at end of code. */
  __DATA_ROM = .; /* Symbol is used by startup for data initialization. */

  .interrupts_ram :
  {
    . = ALIGN(4);
    __VECTOR_RAM__ = .;
    __RAM_START = .;
    __interrupts_ram_start__ = .; /* Create a global symbol at data start. */
    *(.m_interrupts_ram)          /* This is a user defined section. */
    . += M_VECTOR_RAM_SIZE;
    . = ALIGN(4);
    __interrupts_ram_end__ = .;   /* Define a global symbol at data end. */
  } > m_data

  __VECTOR_RAM = DEFINED(__flash_vector_table__) ? ORIGIN(m_interrupts) : __VECTOR_RAM__ ;
  __RAM_VECTOR_TABLE_SIZE = DEFINED(__flash_vector_table__) ? 0x0 : (__interrupts_ram_end__ - __interrupts_ram_start__) ;

  .data : AT(__DATA_ROM)
  {
    . = ALIGN(4);
    __DATA_RAM = .;
    __data_start__ = .;      /* Create a global symbol at data start. */
    *(.data)                 /* .data sections */
    *(.data*)                /* .data* sections */
    . = ALIGN(4);
    __data_end__ = .;        /* Define a global symbol at data end. */
  } > m_data

  __DATA_END = __DATA_ROM + (__data_end__ - __data_start__);
  __CODE_ROM = __DATA_END; /* Symbol is used by code initialization. */

  .code : AT(__CODE_ROM)
  {
    . = ALIGN(4);
    __CODE_RAM = .;
    __code_start__ = .;      /* Create a global symbol at code start. */
    __code_ram_start__ = .;
    *(.code_ram)             /* Custom section for storing code in RAM */
    . = ALIGN(4);
    __code_end__ = .;        /* Define a global symbol at code end. */
    __code_ram_end__ = .;
  } > m_data

  __CODE_END = __CODE_ROM + (__code_end__ - __code_start__);
  __CUSTOM_ROM = __CODE_END;

  /* Custom Section Block that can be used to place data at absolute address. */
  /* Use __attribute__((section (".customSection"))) to place data here. */
  .customSectionBlock  ORIGIN(m_data_2) : AT(__CUSTOM_ROM)
  {
    __customSection_start__ = .;
    KEEP(*(.customSection))  /* Keep section even if not referenced. */
    __customSection_end__ = .;
  } > m_data_2
  __CUSTOM_END = __CUSTOM_ROM + (__customSection_end__ - __customSection_start__);

  /* NXP Fls access code (Fls_Flash_AccessCode, section .acfls_code_rom):
     stored in FLASH; Fls_LoadAc copies it to the RAM addresses configured
     via FlsAcErase/FlsAcWrite (see FlsAcLoadOnJobStart) at every job start,
     so erase/program never execute from the busy flash bank. */
  .acfls_code_rom ALIGN(4) :
  {
    Fls_ACEraseRomStart = .;
    KEEP(*(.acfls_code_rom))
    Fls_ACEraseSize = SIZEOF(.acfls_code_rom);
  } > m_text
  Fls_ACWriteRomStart = Fls_ACEraseRomStart;
  Fls_ACWriteSize = Fls_ACEraseSize;

  /* Uninitialized data section. */
  .bss_sram_l (NOLOAD) :
  {
    . = ALIGN(4);
    *(.bss_sram_l*);
    . = ALIGN(4);
  } > m_data

  /* Fls access code RAM buffers (FlsAcErase=0x20005800, FlsAcWrite=0x20005900,
     see EB FlsConfigSet) - reserved so .bss/heap/stack stay clear of them.
     AC code is copied here by Fls_LoadAc and EXECUTED from SRAM_U
     (S32K1xx RM: SRAM_L does not support code execution). */
  .fls_ac_ram ORIGIN(m_data_2) (NOLOAD) :
  {
    . += 0x200;
  } > m_data_2

  .bss (NOLOAD) :
  {
    /* This is used by the startup in order to initialize the .bss section. */
    . = ALIGN(4);
    __BSS_START = .;
    __bss_start__ = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
    __BSS_END = .;
  } > m_data_2

   /* Put heap section after the program data */
  .heap :
  {
    . = ALIGN(8);
    __end__ = .;
    __heap_start__ = .;
    PROVIDE(end = .);
    PROVIDE(_end = .);
    PROVIDE(__end = .);
    __HeapBase = .;
    . += HEAP_SIZE;
    __HeapLimit = .;
    __heap_limit = .;
    __heap_end__ = .;
  } > m_data_2

  /* Boot<->App handshake: fixed noinit block at the top of SRAM_U
     (see Common/inc/Boot_Handshake.h). The stack is clamped below it so
     soft resets keep the handshake content intact. */
  __HandshakeBase = ORIGIN(m_data_2) + LENGTH(m_data_2) - 0x20;
  .handshake __HandshakeBase (NOLOAD) :
  {
    . = ALIGN(4);
    . += 0x20;
  } > m_data_2

  /* Initializes stack on the end of block */
  __StackTop   = __HandshakeBase;
  __StackLimit = __StackTop - STACK_SIZE;
  PROVIDE(__stack = __StackTop);
  __RAM_END = __StackTop;

  .stack __StackLimit :
  {
    . = ALIGN(8);
    __stack_start__ = .;
    . += STACK_SIZE;
    __stack_end__ = .;
  } > m_data_2

  .ARM.attributes 0 : { *(.ARM.attributes) }

  ASSERT(__StackLimit >= __HeapLimit, "region m_data_2 overflowed with stack and heap")
}

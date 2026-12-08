/*
** ###################################################################
**     Processor:           S32K144 with 64 KB SRAM
**     Compiler:            GNU C Compiler
**
**     Abstract:
**         Linker file for the GNU C Compiler - RAM FLASH DRIVER image
**
**     Memory map (see Documents/Memory_Map.md and Common/FlashDriverInfo.h):
**         Driver image  0x1FFF8800 - 0x1FFFC7FF  (16KB, this image)
**         Fls AC slots  0x1FFFD000 / 0x1FFFD100  (outside this image)
**
**     The image is downloaded into SRAM_L by the tester (0x34/0x36/0x37)
**     and started by the Boot (routine 0xFF02). Every byte-addressed
**     section uses VMA = LMA (no AT): the downloaded bytes are the running
**     image - there is no startup code, no vector table and no flash
**     configuration. .bss is reserved but not downloaded; the driver
**     clears it itself on first init (FlsDrv_ClearBss).
**
**     No ENTRY-based startup: the only external interface is the
**     FlashDriver_ApiRefType table at FLASH_DRIVER_APIREF_OFFSET (0x20).
** ###################################################################
*/

/* Debugging convenience only - nothing jumps through the ELF entry */
ENTRY(gFlashDriverInfo)

/* Specify the memory areas */
MEMORY
{
  m_driver (RWX)        : ORIGIN = 0x1FFF8800, LENGTH = 0x00004000
}

/* Define output sections */
SECTIONS
{
  /* Fixed-layout header (Common/FlashDriverInfo.h): magic, version,
     crc32 + imageSize patch sentinels. First in the image by contract. */
  .flhdr ORIGIN(m_driver) :
  {
    . = ALIGN(4);
    KEEP(*(.flhdr))
    . = ALIGN(4);
  } > m_driver

  /* API table reference at FLASH_DRIVER_APIREF_OFFSET (0x20):
     one pointer into this image's .rodata, read by the Boot at 0xFF02. */
  .flhdr_apiref :
  {
    . = ALIGN(4);
    KEEP(*(.flhdr_apiref))
    . = ALIGN(4);
  } > m_driver

  /* NXP Fls access code (Fls_Flash_AccessCode, section .acfls_code_rom):
     stored in THIS image (SRAM_L). Fls_LoadAc copies it to the fixed
     SRAM_L slots configured via FlsAcErase/FlsAcWrite (Fls_PBcfg.c,
     0x1FFFD000/0x1FFFD100) at every job start, so erase/program never
     execute from the busy flash bank - and SRAM_L keeps its own RAM
     controller, so the AC spin loop stays fetchable while flash is busy. */
  .acfls_code_rom ALIGN(4) :
  {
    KEEP(*(.acfls_code_rom))
    . = ALIGN(4);
  } > m_driver
  Fls_ACEraseRomStart = ADDR(.acfls_code_rom);
  Fls_ACEraseSize = SIZEOF(.acfls_code_rom);
  Fls_ACWriteRomStart = Fls_ACEraseRomStart;
  Fls_ACWriteSize = Fls_ACEraseSize;

  .text :
  {
    . = ALIGN(4);
    *(.text)                 /* .text sections (code) */
    *(.text*)                /* .text* sections (code) */
    *(.rodata)               /* .rodata sections (constants, strings) */
    *(.rodata*)              /* .rodata* sections (incl. gFlashDriverApi) */
    *(.init)                 /* section used by crti.o files */
    *(.fini)                 /* section used by crtn.o files */
    . = ALIGN(4);
  } > m_driver

  /* Section used by the libgcc.a library for exidx */
  .ARM :
  {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } > m_driver

  /* Initialized data: VMA = LMA (no AT) - the initializers are part of
     the downloaded image, no copy step exists for this image. */
  .data :
  {
    . = ALIGN(4);
    *(.data)                 /* .data sections */
    *(.data*)                /* .data* sections */
    . = ALIGN(4);
  } > m_driver

  /* Zero-initialized data: reserved in RAM, NOT part of the download
     (NOLOAD). Cleared by FlsDrv_ClearBss on first init. */
  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    __FLDRV_BSS_START = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    __FLDRV_BSS_END = .;
  } > m_driver

  /DISCARD/ :
  {
    *(.isr_vector)
    *(.FlashConfig)
    *(.comment)
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }

  ASSERT(__FLDRV_BSS_END <= (ORIGIN(m_driver) + LENGTH(m_driver)),
         "flash driver image overflowed the 16KB area at 0x1FFF8800")
}

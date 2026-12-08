/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Common
 * FileName: FlsDrv_Api.h
 * Author: Ethan_z
 * CreateDate: 2026-12-07
 * Description: Flash API contract between the flash-download state machine
 *              (Boot/src/Fl.c) and the flash backend. The Boot binds its
 *              resident MCAL Fls wrappers at flash-mode entry
 *              (Fl_BindDriver); the host tests bind a stub table, which is
 *              why the table is an indirection instead of direct Fls calls.
 *
 *              Job model: erase/write start an asynchronous job (E_OK +
 *              progress via mainFunction/getJobResult until FLSDRV_JOB_OK/
 *              FAILED); the job source buffer must stay valid until the
 *              job completes. read is a SYNCHRONOUS contract: the bound
 *              implementation must deliver the requested bytes before
 *              returning (the resident Fls wrapper pumps the read job to
 *              completion) - CRC verification calls it per chunk.
 *-----------------------------------------------------------------------------
 */

#ifndef FLSDRV_API_H
#define FLSDRV_API_H

#include "typedefs.h"

/*RAM budget of the downloadable flash driver image (Common/FlashDriverInfo.h
holds the exact addresses). CanTp sizes its RX staging against this: one
4095-byte CanTp block plus the Fl carry buffer must fit the intended
buffers, and the driver download reuses the same block size.*/
#define FLASH_DRIVER_AREA_SIZE (0x4000UL)

/*Job result codes - mirrors MemIf codes without dragging the AUTOSAR
MemIf_Types.h into the Boot/Fl modules.*/
typedef enum
{
    FLSDRV_JOB_OK = 0U,
    FLSDRV_JOB_FAILED = 1U,
    FLSDRV_JOB_PENDING = 2U
} FlsDrv_JobResultType;

typedef struct
{
    Std_ReturnType (*init)(void);                       /*session start: Fls module init*/
    Std_ReturnType (*erase)(uint32 addr, uint32 len);   /*async job, sector aligned*/
    Std_ReturnType (*write)(uint32 addr, const uint8* src, uint32 len); /*async job, 8B aligned*/
    Std_ReturnType (*read)(uint32 addr, uint8* dst, uint32 len);        /*synchronous*/
    void (*mainFunction)(void);                         /*pump the async job*/
    FlsDrv_JobResultType (*getJobResult)(void);
    void (*cancel)(void);
} FlsDrv_ApiType;

#endif /* FLSDRV_API_H */

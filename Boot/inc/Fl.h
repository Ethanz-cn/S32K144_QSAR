/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Boot
 * FileName: Fl.h
 * Description: Flash-download state machine for the downloadable RAM
 *              flash driver (Common/FlashDriverInfo.h) and the App image
 *              on S32K144: erase ledger with erase-before-program
 *              enforcement, 34/36/37 transfer bookkeeping (flash driver
 *              downloads land in RAM), chunked CRC verification and the
 *              whole-image dependency check. The session starts unbound -
 *              all flash work goes through the flash API table
 *              (Common/FlsDrv_Api.h) that only the started driver binds
 *              (0xFF02); the module itself is hardware-free and
 *              host-testable with a stub table (see tests/test_fl.c).
 *-----------------------------------------------------------------------------
 */

#ifndef FL_H
#define FL_H

#include "typedefs.h"
#include "Uds.h"
#include "FlsDrv_Api.h"

/*Outcome of a service entry point: FL_REJECTED means *nrc carries the NRC
for a negative response; FL_ACCEPTED means the positive response is sent by
the Uds handler right away; FL_JOB_STARTED means the Uds layer armed the
responsePending (0x78) flow and Fl delivers the final response itself.*/
typedef enum
{
    FL_REJECTED = 0U,
    FL_ACCEPTED = 1U,
    FL_JOB_STARTED = 2U
} Fl_CallResultType;

/*positive-response result record bytes (71 01 <rid> <result>)*/
#define FL_RESULT_PASS   (0x00U)
#define FL_RESULT_FAIL   (0x01U)

/*Bind the flash API table used for all erase/write jobs of the session.
The firmware enters flash mode UNBOUND (NULL): the tester downloads the
RAM flash driver, validates and starts it (0xFF02 -> Fl_StartDriver), and
only that path binds a table on the target. Host tests bind a stub table
directly (then init happens in Fl_InitSession). Until a backend is bound
AND initialized, erase/transfer requests answer NRC 0x22 (conditions not
correct).*/
void Fl_BindDriver(const FlsDrv_ApiType* api);

/*Session setup: resets the state machine, performs api->init() when a
table is already bound (host tests) and registers the pending-cancel
callback with Uds. Called once by the Boot at flash-mode entry, after
Fl_BindDriver(NULL).*/
void Fl_InitSession(void);

/*0x31 0xFF00 eraseMemory: [addr, addr+len) must be sector-aligned inside the
App region. Starts the erase job; the segment becomes the only valid
erase-ledger entry (re-erasing invalidates previously erased segments).*/
Fl_CallResultType Fl_EraseRoutine(uintptr_t addr, uint32 len, uint8* nrc);

/*0x34 RequestDownload: the range must match an erased ledger entry exactly
(erase-before-program).*/
Fl_CallResultType Fl_DownloadRequest(uintptr_t addr, uint32 len, uint8* nrc);

/*0x36 TransferData: counter-checked payload, staged copy + write job
(FL_JOB_STARTED, final 76 <counter> on completion).*/
Fl_CallResultType Fl_TransferData(uint8 blockCounter, const uint8* data, uint16 length, uint8* nrc);

/*0x37 RequestTransferExit: closes the segment when everything arrived; an
incomplete transfer silently resets the download state (still 0x77).*/
Fl_CallResultType Fl_ExitTransfer(uint8* nrc);

/*0x31 0x0202 checkMemory: CRC-32 over the received bytes of the addressed
segment (chunked job over the memory-mapped flash). Marks the segment
checksum-valid on match, invalid on mismatch.*/
Fl_CallResultType Fl_CheckMemory(uintptr_t addr, uint32 len, uint32 crc, uint8* nrc);

/*0x31 0xFF01 checkProgrammingDependencies: the segment erased, programmed
and checksum-valid plus App-image metadata (magic + whole-image CRC at
APP_IMAGE_INFO_ADDR). Chunked job over the memory-mapped flash.*/
Fl_CallResultType Fl_DependencyRoutine(uint8* nrc);

/*Main-loop pump: drives erase/write jobs and the chunked CRC
verifications. Call every Boot main-loop pass.*/
void Fl_MainFunction(void);

/*Aborts a running erase/write job (api->cancel) and resets the download
state. Invoked through Uds_SetPendingCancelCb when a new request
interrupts a pending service. The bound API stays initialized - the
tester can restart the sequence without re-initialization.*/
void Fl_CancelJob(void);

/*UDS request handlers for the four flashing services - the Boot registers
them with Uds_SetFlashingHandlers() at flash-mode entry. Parsing and the
positive/negative response composition live here, the transfer state
machine above does the work.*/
void Fl_ProcessRoutineControl(const uint8* request, uint16 length);
void Fl_ProcessRequestDownload(const uint8* request, uint16 length);
void Fl_ProcessTransferData(const uint8* request, uint16 length);
void Fl_ProcessExitTransfer(const uint8* request, uint16 length);

#endif /* FL_H */

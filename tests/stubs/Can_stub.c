/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: Can_stub.c
 * Description: Implementation of the stubbed Can.h: Can_Write captures
 *              every transmitted frame so tests can assert on bus content.
 *-----------------------------------------------------------------------------
 */

#include <string.h>
#include "Can.h"
#include "Manual_CanIf.h"

#define CAN_STUB_MAX_FRAMES 64U

typedef struct
{
    Can_IdType  id;
    uint8       data[8U];
} CanStub_FrameType;

static CanStub_FrameType gCaptured[CAN_STUB_MAX_FRAMES];
static uint16 gCapturedCount = 0U;
static uint16 gConfirmedCount = 0U;   /*frames already TX-confirmed*/

Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType* PduInfoPtr)
{
    (void)Hth;
    if((PduInfoPtr == NULL_PTR) || (PduInfoPtr->sdu == NULL_PTR))
    {
        return E_NOT_OK;
    }
    if(gCapturedCount >= CAN_STUB_MAX_FRAMES)
    {
        return E_NOT_OK;
    }
    gCaptured[gCapturedCount].id = PduInfoPtr->id;
    (void)memcpy(gCaptured[gCapturedCount].data, PduInfoPtr->sdu, 8U);
    gCapturedCount++;
    return E_OK;
}

uint16 CanStub_TxCaptured(void)
{
    return gCapturedCount;
}

const uint8* CanStub_TxFrame(uint16 index)
{
    if(index >= gCapturedCount)
    {
        return NULL_PTR;
    }
    return gCaptured[index].data;
}

Can_IdType CanStub_TxId(uint16 index)
{
    if(index >= gCapturedCount)
    {
        return 0U;
    }
    return gCaptured[index].id;
}

void CanStub_TxReset(void)
{
    (void)memset(gCaptured, 0, sizeof(gCaptured));
    gCapturedCount = 0U;
    gConfirmedCount = 0U;
}

void CanStub_TxConfirmPending(void)
{
    /*every frame that reached the bus gets its TX-done interrupt: route
    CanIf -> CanTp -> Uds exactly like the CAN ISR in the firmware*/
    while(gConfirmedCount < gCapturedCount)
    {
        gConfirmedCount++;
        CanIf_TxConfirmation(Pdu_Tx_Uds);
    }
}

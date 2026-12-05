/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_cantp.c
 * Description: CanTp state machine tests on the host: single frame RX/TX
 *              with confirmation, first-frame/flow-control/consecutive
 *              frame sequences in both directions, and the sequence error
 *              reset path.
 *-----------------------------------------------------------------------------
 */

#include "test_framework.h"
#include "CanTp.h"
#include "Manual_CanIf.h"
#include "Can.h"
#include <string.h>

#define TP_TEST_PAYLOAD_LEN 12U

static uint8  gRxPayload[CAN_TP_MAX_DATA_LEN];
static uint16 gRxLen;
static int    gRxCalls;
static int    gTxConfirms;

static void rx_cb(PduIdType pduId, const uint8* data, uint16 length)
{
    (void)pduId;
    memcpy(gRxPayload, data, length);
    gRxLen = length;
    gRxCalls++;
}

static void tx_cb(PduIdType pduId)
{
    (void)pduId;
    gTxConfirms++;
}

static void tp_setup(void)
{
    CanTp_Init();
    CanTp_SetRxIndicationCb(rx_cb);
    CanTp_SetTxConfirmationCb(tx_cb);
    memset(gRxPayload, 0, sizeof(gRxPayload));
    gRxLen = 0U;
    gRxCalls = 0;
    gTxConfirms = 0;
    CanStub_TxReset();
}

static void inject_rx(Can_IdType canId, const uint8* frame)
{
    Can_HwType  mb;
    PduInfoType pdu;
    uint8       copy[8U];

    memcpy(copy, frame, 8U);
    mb.CanId = canId;
    pdu.SduDataPtr = copy;
    pdu.SduLength = 8U;
    CanIf_RxIndication(&mb, &pdu);
    CanTp_MainFunction();
}

static void test_sf_rx_delivers_payload(void)
{
    const uint8 sf[] = {0x02U, 0x10U, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

    tp_setup();
    inject_rx(CAN_TP_RX_CAN_ID, sf);
    TF_ASSERT_EQ(gRxCalls, 1);
    TF_ASSERT_EQ(gRxLen, 2);
    TF_ASSERT_TRUE((gRxPayload[0] == 0x10U) && (gRxPayload[1] == 0x03U));
    TF_ASSERT_EQ(CanTp_GetState(), CAN_TP_STATE_IDLE);
}

static void test_sf_tx_and_confirmation(void)
{
    const uint8 msg[] = {0x10U, 0x03U};
    const uint8 exp[] = {0x02U, 0x10U, 0x03U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

    tp_setup();
    TF_ASSERT_EQ(CanTp_Send(CAN_TP_TX_PDU_ID, msg, 2U), E_OK);
    CanTp_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0), exp, 8);
    TF_ASSERT_EQ(gTxConfirms, 0);
    CanIf_TxConfirmation(Pdu_Tx_Uds);
    TF_ASSERT_EQ(gTxConfirms, 1);
    TF_ASSERT_EQ(CanTp_GetState(), CAN_TP_STATE_IDLE);
}

static void test_ff_rx_sends_fc_then_completes(void)
{
    const uint8 ff[] = {0x10U, 0x0CU, 0xA0U, 0xA1U, 0xA2U, 0xA3U, 0xA4U, 0xA5U};
    const uint8 cf[] = {0x21U, 0xA6U, 0xA7U, 0xA8U, 0xA9U, 0xAAU, 0xABU, 0x00U};
    const uint8 expFc[] = {0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};
    const uint8 expPayload[TP_TEST_PAYLOAD_LEN] =
        {0xA0U, 0xA1U, 0xA2U, 0xA3U, 0xA4U, 0xA5U, 0xA6U, 0xA7U, 0xA8U, 0xA9U, 0xAAU, 0xABU};

    tp_setup();
    inject_rx(CAN_TP_RX_CAN_ID, ff);
    TF_ASSERT_EQ(gRxCalls, 0);                       /*not complete yet*/
    /*the FC leaves one mainfunction pass after the FF was received*/
    CanTp_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);           /*flow control out*/
    TF_ASSERT_MEM(CanStub_TxFrame(0), expFc, 8);
    CanIf_TxConfirmation(Pdu_Tx_Uds);                /*FC left the bus*/

    inject_rx(CAN_TP_RX_CAN_ID, cf);
    TF_ASSERT_EQ(gRxCalls, 1);
    TF_ASSERT_EQ(gRxLen, TP_TEST_PAYLOAD_LEN);
    TF_ASSERT_MEM(gRxPayload, expPayload, TP_TEST_PAYLOAD_LEN);
    TF_ASSERT_EQ(CanTp_GetState(), CAN_TP_STATE_IDLE);
}

static void test_rx_sequence_error_resets(void)
{
    const uint8 ff[] = {0x10U, 0x0CU, 0xA0U, 0xA1U, 0xA2U, 0xA3U, 0xA4U, 0xA5U};
    const uint8 cfWrongSeq[] = {0x22U, 0xA6U, 0xA7U, 0xA8U, 0xA9U, 0xAAU, 0xABU, 0x00U};

    tp_setup();
    inject_rx(CAN_TP_RX_CAN_ID, ff);
    CanTp_MainFunction();                            /*FC out one pass later*/
    CanIf_TxConfirmation(Pdu_Tx_Uds);
    inject_rx(CAN_TP_RX_CAN_ID, cfWrongSeq);         /*expects SN 0x01*/
    TF_ASSERT_EQ(gRxCalls, 0);
    TF_ASSERT_EQ(CanTp_GetState(), CAN_TP_STATE_IDLE);
}

static void test_tx_multi_frame_with_fc(void)
{
    const uint8 msg[TP_TEST_PAYLOAD_LEN] =
        {0xB0U, 0xB1U, 0xB2U, 0xB3U, 0xB4U, 0xB5U, 0xB6U, 0xB7U, 0xB8U, 0xB9U, 0xBAU, 0xBBU};
    const uint8 expFf[] = {0x10U, 0x0CU, 0xB0U, 0xB1U, 0xB2U, 0xB3U, 0xB4U, 0xB5U};
    const uint8 expCf[] = {0x21U, 0xB6U, 0xB7U, 0xB8U, 0xB9U, 0xBAU, 0xBBU, 0x00U};
    const uint8 fc[] = {0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

    tp_setup();
    TF_ASSERT_EQ(CanTp_Send(CAN_TP_TX_PDU_ID, msg, TP_TEST_PAYLOAD_LEN), E_OK);
    CanTp_MainFunction();
    TF_ASSERT_MEM(CanStub_TxFrame(0), expFf, 8);
    CanIf_TxConfirmation(Pdu_Tx_Uds);                /*FF confirmed*/

    inject_rx(CAN_TP_RX_CAN_ID, fc);                 /*tester grants the bus*/
    CanTp_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 2);
    TF_ASSERT_MEM(CanStub_TxFrame(1), expCf, 8);
    CanIf_TxConfirmation(Pdu_Tx_Uds);                /*CF confirmed*/
    TF_ASSERT_EQ(gTxConfirms, 1);                    /*one confirmation at the end*/
    TF_ASSERT_EQ(CanTp_GetState(), CAN_TP_STATE_IDLE);
}

static void test_send_8_bytes_uses_first_frame(void)
{
    const uint8 msg[8U] = {0xC0U, 0xC1U, 0xC2U, 0xC3U, 0xC4U, 0xC5U, 0xC6U, 0xC7U};
    const uint8 expFf[] = {0x10U, 0x08U, 0xC0U, 0xC1U, 0xC2U, 0xC3U, 0xC4U, 0xC5U};

    tp_setup();
    /*8 bytes > CAN_TP_SF_DL_MAX (7): must go out as FF, not SF*/
    TF_ASSERT_EQ(CanTp_Send(CAN_TP_TX_PDU_ID, msg, 8U), E_OK);
    CanTp_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0), expFf, 8);
}

static const tf_case gCases[] =
{
    {"cantp/single frame rx delivers payload", test_sf_rx_delivers_payload},
    {"cantp/single frame tx with confirmation", test_sf_tx_and_confirmation},
    {"cantp/FF rx sends FC then completes on CF", test_ff_rx_sends_fc_then_completes},
    {"cantp/rx sequence error resets the receiver", test_rx_sequence_error_resets},
    {"cantp/multi frame tx with tester flow control", test_tx_multi_frame_with_fc},
    {"cantp/8-byte message goes out as first frame", test_send_8_bytes_uses_first_frame},
};

int run_cantp_tests(void)
{
    TF_RUN(gCases);
    return TF_SUMMARY();
}

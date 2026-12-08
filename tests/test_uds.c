/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR host tests
 * FileName: test_uds.c
 * Description: Uds module tests on the host: role-based session support,
 *              the 10 02 App->Boot handover (handshake record + immediate
 *              reset, no response), Boot-side 10 02/announce, ECUReset
 *              response-then-reset ordering and the P3 fallback timer.
 *              Requests are injected through the real CanIf RX queue and
 *              responses are asserted on the captured Can_Write frames -
 *              the same bytes a tester would see on the bus.
 *-----------------------------------------------------------------------------
 */

#include "test_framework.h"
#include "Uds.h"
#include "CanTp.h"
#include "Manual_CanIf.h"
#include "Boot_Handshake.h"
#include "Can.h"
#include "Mcu.h"
#include "test_globals.h"
#include <string.h>

/*---- expected bus frames (8 bytes, CanTp zero pads) ----*/
static const uint8 EXP_POS_DEFAULT[]  = {0x06U, 0x50U, 0x01U, 0x00U, 0x32U, 0x01U, 0xF4U, 0x00U};
static const uint8 EXP_POS_PROG[]     = {0x06U, 0x50U, 0x02U, 0x00U, 0x32U, 0x01U, 0xF4U, 0x00U};
static const uint8 EXP_POS_EXTENDED[] = {0x06U, 0x50U, 0x03U, 0x00U, 0x32U, 0x01U, 0xF4U, 0x00U};
static const uint8 EXP_NRC_SEQ[]      = {0x03U, 0x7FU, 0x10U, 0x24U, 0x00U, 0x00U, 0x00U, 0x00U};
static const uint8 EXP_NRC_SUBFN[]    = {0x03U, 0x7FU, 0x10U, 0x12U, 0x00U, 0x00U, 0x00U, 0x00U};
static const uint8 EXP_NRC_SVC[]      = {0x03U, 0x7FU, 0x35U, 0x11U, 0x00U, 0x00U, 0x00U, 0x00U};

/*---- helpers ----*/

static void uds_setup(Uds_RoleType role, uint8 session)
{
    Uds_Init(role, session);
    CanStub_TxReset();
    McuStub_ResetClear();
    memset(g_testHandshake, 0, sizeof(g_testHandshake));
}

/*inject a request the way the CAN ISR would, then run one Uds_MainFunction
pass: the RX queue is drained into Uds_RxIndication and the response frame
is flushed to Can_Write within the same pass*/
static void send_request(const uint8* req, uint16 len)
{
    Can_HwType   mb;
    PduInfoType  pdu;
    uint8        frame[8U];

    memcpy(frame, req, len);
    mb.CanId = CAN_TP_RX_CAN_ID;
    pdu.SduDataPtr = frame;
    pdu.SduLength = 8U;
    CanIf_RxIndication(&mb, &pdu);
    Uds_MainFunction();
}

static const Boot_HandshakeType* handshake(void)
{
    return (const Boot_HandshakeType*)g_testHandshake;
}

/*---- App role ----*/

static void test_app_default_10_02_is_sequence_error(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x02U};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_NRC_SEQ, 8);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_DEFAULT);
    TF_ASSERT_EQ(McuStub_ResetCount(), 0);
    TF_ASSERT_EQ(handshake()->magic, 0UL);
}

static void test_app_10_03_positive_response(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x03U};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_POS_EXTENDED, 8);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_EXTENDED);
    TF_ASSERT_EQ(McuStub_ResetCount(), 0);
}

static void test_app_extended_10_02_hands_over_to_boot(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x02U};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_EXTENDED);
    send_request(req, 3U);
    /*no response on the bus - Boot owns the 50 02 after the reset*/
    TF_ASSERT_EQ(CanStub_TxCaptured(), 0);
    TF_ASSERT_EQ(McuStub_ResetCount(), 1);
    TF_ASSERT_EQ(handshake()->magic, 0x42464C53UL);
    TF_ASSERT_EQ(handshake()->cmd, BOOT_CMD_ENTER_FLASHING);
    TF_ASSERT_EQ(handshake()->param0, 0x02UL);
    TF_ASSERT_EQ(handshake()->param1, 0UL);
    /*the App session itself is not switched*/
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_EXTENDED);
}

static void test_app_extended_10_82_suppressed_handover(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x82U};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_EXTENDED);
    send_request(req, 3U);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 0);
    TF_ASSERT_EQ(McuStub_ResetCount(), 1);
    /*raw subfunction byte with the suppress bit travels to Boot*/
    TF_ASSERT_EQ(handshake()->param0, 0x82UL);
}

/*---- Boot role ----*/

static void test_boot_default_10_02_positive_response(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x02U};

    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_POS_PROG, 8);
    TF_ASSERT_EQ(CanStub_TxId(0), CAN_TP_TX_CAN_ID);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_PROGRAMMING);
    TF_ASSERT_EQ(McuStub_ResetCount(), 0);
    TF_ASSERT_EQ(handshake()->magic, 0UL);   /*Boot never writes the handshake*/
}

static void test_boot_10_03_not_supported(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x03U};

    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_NRC_SUBFN, 8);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_DEFAULT);
}

static void test_boot_10_01_back_to_default(void)
{
    const uint8 req[] = {0x02U, 0x10U, 0x01U};

    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_PROGRAMMING);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_POS_DEFAULT, 8);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_DEFAULT);
}

static void test_boot_announce_session_flushes_50_02(void)
{
    /*flash mode entry after the App handover: session restored by Uds_Init,
    the deferred 50 02 goes out on the first mainfunction pass*/
    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_PROGRAMMING);
    Uds_AnnounceSession(Uds_GetSession());
    TF_ASSERT_EQ(CanStub_TxCaptured(), 0);   /*queued, not yet on the bus*/
    Uds_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_POS_PROG, 8);
    /*App role must ignore announce calls*/
    uds_setup(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    Uds_AnnounceSession(Uds_GetSession());
    Uds_MainFunction();
    TF_ASSERT_EQ(CanStub_TxCaptured(), 0);
}

static void test_boot_p3_timeout_falls_back_to_default(void)
{
    int i;

    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_PROGRAMMING);
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_PROGRAMMING);
    /*P3 = 5s at a 5ms mainfunction cadence*/
    for(i = 0; i < 1100; i++)
    {
        Uds_MainFunction();
    }
    TF_ASSERT_EQ(Uds_GetSession(), UDS_SESSION_DEFAULT);
}

/*---- common services ----*/

static void test_ecu_reset_responds_then_resets(void)
{
    const uint8 req[] = {0x02U, 0x11U, 0x01U};
    const uint8 exp[] = {0x02U, 0x51U, 0x01U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

    uds_setup(UDS_ROLE_BOOT, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), exp, 8);
    /*the reset waits until the response has left the bus*/
    TF_ASSERT_EQ(McuStub_ResetCount(), 0);
    CanIf_TxConfirmation(Pdu_Tx_Uds);
    TF_ASSERT_EQ(McuStub_ResetCount(), 1);
}

static void test_read_vin_did_multiframe_response(void)
{
    /*62 F1 90 + "S32K144-QSAR-0001" = 20 bytes: FF + 2 CFs*/
    const uint8 req[]  = {0x03U, 0x22U, 0xF1U, 0x90U};
    const uint8 exp0[] = {0x10U, 0x14U, 0x62U, 0xF1U, 0x90U, 'S', '3', '2'};
    const uint8 exp1[] = {0x21U, 'K', '1', '4', '4', '-', 'Q', 'S'};
    const uint8 exp2[] = {0x22U, 'A', 'R', '-', '0', '0', '0', '1'};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    send_request(req, 4U);
    TF_ASSERT_EQ(CanStub_TxCaptured(), 1);   /*FF flushed with the request pass*/
    TF_ASSERT_MEM(CanStub_TxFrame(0), exp0, 8);
    CanIf_TxConfirmation(Pdu_Tx_Uds);        /*FF confirmed -> wait for FC*/
    {
        Can_HwType  mb;
        PduInfoType pdu;
        uint8       fc[8U] = {0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U};

        mb.CanId = CAN_TP_RX_CAN_ID;
        pdu.SduDataPtr = fc;
        pdu.SduLength = 8U;
        CanIf_RxIndication(&mb, &pdu);
        Uds_MainFunction();                  /*FC accepted -> first CF out*/
        CanIf_TxConfirmation(Pdu_Tx_Uds);    /*CF confirmed -> bus free again*/
        Uds_MainFunction();                  /*second CF (BS=0, STmin=0)*/
    }
    TF_ASSERT_EQ(CanStub_TxCaptured(), 3);
    TF_ASSERT_MEM(CanStub_TxFrame(1), exp1, 8);
    TF_ASSERT_MEM(CanStub_TxFrame(2), exp2, 8);
}

static void test_unknown_service_gets_service_not_supported(void)
{
    const uint8 req[] = {0x02U, 0x35U, 0x00U};

    uds_setup(UDS_ROLE_APP, UDS_SESSION_DEFAULT);
    send_request(req, 3U);
    TF_ASSERT_MEM(CanStub_TxFrame(0), EXP_NRC_SVC, 8);
}

static const tf_case gCases[] =
{
    {"uds/app default 10 02 -> NRC 0x24", test_app_default_10_02_is_sequence_error},
    {"uds/app 10 03 -> 50 03", test_app_10_03_positive_response},
    {"uds/app extended 10 02 -> handshake + reset, no response", test_app_extended_10_02_hands_over_to_boot},
    {"uds/app extended 10 82 -> suppressed handover", test_app_extended_10_82_suppressed_handover},
    {"uds/boot default 10 02 -> 50 02", test_boot_default_10_02_positive_response},
    {"uds/boot 10 03 -> NRC 0x12", test_boot_10_03_not_supported},
    {"uds/boot 10 01 -> back to default", test_boot_10_01_back_to_default},
    {"uds/boot announce session flushes 50 02 (App ignores it)", test_boot_announce_session_flushes_50_02},
    {"uds/boot P3 timeout falls back to default", test_boot_p3_timeout_falls_back_to_default},
    {"uds/11 01 responds 51 01, resets after TxConfirmation", test_ecu_reset_responds_then_resets},
    {"uds/22 F1 90 VIN multiframe response", test_read_vin_did_multiframe_response},
    {"uds/unknown service -> NRC 0x11", test_unknown_service_gets_service_not_supported},
};

int run_uds_tests(void)
{
    TF_RUN(gCases);
    return TF_SUMMARY();
}

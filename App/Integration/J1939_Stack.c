/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: App (Integration)
 * FileName: J1939_Stack.c
 * Author: Ethan_z
 * CreateDate: 2026-11-08
 * Description: Glue layer between Open-SAE-J1939 and the Manual CanIf (CAN1)
 *-----------------------------------------------------------------------------
 */

#include "J1939_Stack.h"
#include "Manual_CanIf.h"
#include "Hardware.h"
/*J1939_Stack_MainFunction runs in the App 10ms cycle; the TP pacing delay
needs the CMSIS-RTOS2 API - legal here, the App layer owns its yielding
waits (see also ext_flash.c)*/
#include "cmsis_os.h"

/*Driver reports/strips the extended flag in bit31*/
#define J1939_ID_MASK_29BIT  0x1FFFFFFFUL

/*~6KB instance, placed in SRAM_L because SRAM_U .bss space is tight*/
__attribute__((section(".bss_sram_l")))
J1939 g_j1939;

/*Default ECU identity used when no copy is stored in flash.
TODO: fill the NAME fields and the preferred address for the real product*/
static const Information_this_ECU cJ1939DefaultEcuInfo =
{
    .this_name.identity_number          = 0x000123U,   /*ECU serial number, 21bit*/
    .this_name.manufacturer_code        = 0x0111U,     /*manufacturer code, 11bit*/
    .this_name.function_instance        = 0U,
    .this_name.ECU_instance             = 0U,
    .this_name.function                 = 0U,          /*0 = not specified in J1939-81*/
    .this_name.vehicle_system           = 0U,
    .this_name.arbitrary_address_capable = 1U,         /*address negotiation supported*/
    .this_name.industry_group           = 0U,          /*0 = global*/
    .this_name.vehicle_system_instance  = 0U,
    .this_ECU_address                   = 0xF1U        /*preferred source address*/
};

/*Embedded replacement of the PC (fopen) based implementation, see
Save_Load_Struct.c of the original library. Startup_ECU fails when
Load_Struct returns false, so it always returns true here*/
bool Load_Struct(uint8_t data[], uint32_t data_length, char file_name[])
{
    (void)file_name;
    if((data == NULL) || (data_length > sizeof(Information_this_ECU)))
    {
        return false;
    }
    (void)memcpy(data, &cJ1939DefaultEcuInfo, data_length);
    return true;
}

bool Save_Struct(uint8_t data[], uint32_t data_length, char file_name[])
{
    /*Nothing to do: persistence (W25Qxx) can be added later*/
    (void)data;
    (void)data_length;
    (void)file_name;
    return true;
}

/*Open-SAE-J1939 CAN callbacks, mapped onto CAN1 through the Manual CanIf*/
static void J1939_CbSend(uint32_t ID, uint8_t DLC, uint8_t data[])
{
    (void)CanIf_TransmitJ1939Frame((Can_IdType)ID, data, (PduLengthType)DLC);
}

static void J1939_CbRead(uint32_t* ID, uint8_t data[], bool* is_new_message)
{
    Can_IdType canId;
    PduLengthType len;

    if(CanIf_GetJ1939Frame(&canId, data, &len) == TRUE)
    {
        /*Strip the extended flag, the library works on the raw 29bit ID*/
        *ID = (uint32_t)(canId & (Can_IdType)J1939_ID_MASK_29BIT);
        *is_new_message = true;
    }
    else
    {
        *is_new_message = false;
    }
}

static void J1939_CbDelayMs(uint8_t milliseconds)
{
    /*Called from the TP BAM pacing (100ms), must run in a thread context*/
    osDelay(milliseconds);
}

void J1939_Stack_Init(void)
{
    (void)memset(&g_j1939, 0, sizeof(g_j1939));
    CAN_Set_Callback_Functions(J1939_CbSend, J1939_CbRead, NULL, J1939_CbDelayMs);
    /*Claims the address and asks the other ECUs for their names*/
    (void)Open_SAE_J1939_Startup_ECU(&g_j1939);
}

void J1939_Stack_MainFunction(void)
{
    /*The library processes one frame per call, drain the whole queue*/
    while(RX_MSG_NONE != Open_SAE_J1939_Listen_For_Messages(&g_j1939))
    {
        /*no extra work*/
    }
}

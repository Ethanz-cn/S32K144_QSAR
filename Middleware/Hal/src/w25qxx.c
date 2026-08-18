/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: w25qxx.c
 * Author: Ethan_z
 * CreateDate: 2026-08-09 19:50:49
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "w25qxx.h"
#include "Spi.h"

uint8_t W25QXX_ReadSR(uint8_t regno)
{
    uint8_t byte=0,command=0;
    Spi_DataBufferType W25QXX_TxBuffer[2];
    Spi_DataBufferType W25QXX_RxBuffer[2];

    switch(regno)
    {
        case 1:
            command=W25X_ReadStatusReg1;
            break;
        case 2:
            command=W25X_ReadStatusReg2;
            break;
        case 3:
            command=W25X_ReadStatusReg3;
            break;
        default:
            command=W25X_ReadStatusReg1;
            break;
    }
    W25QXX_TxBuffer[0] = command;
    W25QXX_TxBuffer[1] = Dummy_Byte;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_TxBuffer, W25QXX_RxBuffer, 2);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
    byte = W25QXX_RxBuffer[1];

    return byte;
}

void W25QXX_Write_SR(uint8_t regno,uint8_t sr)
{
    uint8_t command=0;
    Spi_DataBufferType W25QXX_TxBuffer[2];
    
    switch(regno)
    {
        case 1:
            command=W25X_WriteStatusReg1;
            break;
        case 2:
            command=W25X_WriteStatusReg2;
            break;
        case 3:
            command=W25X_WriteStatusReg3;
            break;
        default:
            command=W25X_WriteStatusReg1;
            break;
    }
    W25QXX_TxBuffer[0] = command;
    W25QXX_TxBuffer[1] = sr;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_TxBuffer, NULL_PTR, 2);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

void W25QXX_Write_Enable(void)
{
    Spi_DataBufferType W25QXX_TxBuffer[1];
    W25QXX_TxBuffer[0] = W25X_WriteEnable;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_TxBuffer, NULL_PTR, 1);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

void W25QXX_Write_Disable(void)
{
    Spi_DataBufferType W25QXX_TxBuffer[1];
    W25QXX_TxBuffer[0] = W25X_WriteDisable;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_TxBuffer, NULL_PTR, 1);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

uint16_t W25QXX_ReadID(void)
{
    Spi_DataBufferType W25QXX_TxBuffer[6];
    Spi_DataBufferType W25QXX_RxBuffer[6];
    uint16_t Temp = 0;

    W25QXX_TxBuffer[0] = W25X_ManufactDeviceID;
    W25QXX_TxBuffer[1] = Dummy_Byte;
    W25QXX_TxBuffer[2] = Dummy_Byte;
    W25QXX_TxBuffer[3] = Dummy_Byte;
    W25QXX_TxBuffer[4] = Dummy_Byte;
    W25QXX_TxBuffer[5] = Dummy_Byte;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_TxBuffer, W25QXX_RxBuffer, 6);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
    Temp |= W25QXX_RxBuffer[4];
    Temp |= (W25QXX_RxBuffer[5])<<8;

    return Temp;
}

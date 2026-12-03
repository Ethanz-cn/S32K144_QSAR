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

/*---------------- read/write/erase (MCAL Spi EB pattern) ----------------*/

/*One Spi_SetupEB transfer = one CS-framed transaction (CS handled by the
Spi channel, same as ReadID above). Chunk length capped so the EB buffers
stay small; streamed ops (Read/RMW Write) loop chunks of one page (256B).
The sector RMW buffer goes to SRAM_L like the J1939 instance (SRAM_U is
tight). Access from a single task context only (no locking).*/
#define W25QXX_PAGE_SIZE      256UL
#define W25QXX_SECTOR_SIZE    4096UL
#define W25QXX_SPI_CHUNK_MAX  (4U + W25QXX_PAGE_SIZE)  /*cmd + 24bit addr + page*/
#define W25QXX_BUSY_LOOPS     500000U   /*bounded wait: ~sector erase time*/

static Spi_DataBufferType W25QXX_SpiTxBuf[W25QXX_SPI_CHUNK_MAX];
static Spi_DataBufferType W25QXX_SpiRxBuf[W25QXX_SPI_CHUNK_MAX];
__attribute__((section(".bss_sram_l")))
static uint8_t W25QXX_BUFFER[W25QXX_SECTOR_SIZE];

void W25QXX_Wait_Busy(void)
{
    uint32_t guard;

    for(guard = 0U; guard < W25QXX_BUSY_LOOPS; guard++)
    {
        if((W25QXX_ReadSR(1) & WIP_Flag) == 0U)
        {
            break;
        }
    }
}

/*Read NumByteToRead bytes starting at ReadAddr (24bit). Streams in page
chunks; data received from Spi index 4 (cmd + 3 address bytes before it)*/
void W25QXX_Read(uint8_t* pBuffer, uint32_t ReadAddr, uint16_t NumByteToRead)
{
    uint16_t done = 0U;

    while(done < NumByteToRead)
    {
        uint16_t chunk = (uint16_t)(NumByteToRead - done);
        uint16_t i;
        uint32_t addr = ReadAddr + done;

        if(chunk > W25QXX_PAGE_SIZE)
        {
            chunk = W25QXX_PAGE_SIZE;
        }

        W25QXX_SpiTxBuf[0] = W25X_ReadData;
        W25QXX_SpiTxBuf[1] = (Spi_DataBufferType)(addr >> 16);
        W25QXX_SpiTxBuf[2] = (Spi_DataBufferType)(addr >> 8);
        W25QXX_SpiTxBuf[3] = (Spi_DataBufferType)addr;
        for(i = 4U; i < (chunk + 4U); i++)
        {
            W25QXX_SpiTxBuf[i] = Dummy_Byte;
        }

        Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_SpiTxBuf, W25QXX_SpiRxBuf, (uint16)(chunk + 4U));
        Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);

        for(i = 0U; i < chunk; i++)
        {
            pBuffer[done + i] = W25QXX_SpiRxBuf[4 + i];
        }
        done = (uint16_t)(done + chunk);
    }
}

/*Program within ONE page (max 256B, must not cross the page boundary):
write enable, cmd + 24bit addr + data, then wait for the internal write*/
void W25QXX_Write_Page(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
{
    uint16_t i;

    W25QXX_Write_Enable();

    W25QXX_SpiTxBuf[0] = W25X_PageProgram;
    W25QXX_SpiTxBuf[1] = (Spi_DataBufferType)(WriteAddr >> 16);
    W25QXX_SpiTxBuf[2] = (Spi_DataBufferType)(WriteAddr >> 8);
    W25QXX_SpiTxBuf[3] = (Spi_DataBufferType)WriteAddr;
    for(i = 0U; i < NumByteToWrite; i++)
    {
        W25QXX_SpiTxBuf[4 + i] = pBuffer[i];
    }

    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_SpiTxBuf, NULL_PTR, (uint16)(NumByteToWrite + 4U));
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);

    W25QXX_Wait_Busy();
}

/*Write without erase check: splits the data into page-aligned pieces*/
void W25QXX_Write_NoCheck(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
{
    uint16_t pageremain = (uint16_t)(W25QXX_PAGE_SIZE - (WriteAddr % W25QXX_PAGE_SIZE));

    if(NumByteToWrite <= pageremain)
    {
        pageremain = NumByteToWrite;
    }

    while(1)
    {
        W25QXX_Write_Page(pBuffer, WriteAddr, pageremain);
        if(NumByteToWrite == pageremain)
        {
            break;
        }
        pBuffer += pageremain;
        WriteAddr += pageremain;
        NumByteToWrite = (uint16_t)(NumByteToWrite - pageremain);
        if(NumByteToWrite > W25QXX_PAGE_SIZE)
        {
            pageremain = W25QXX_PAGE_SIZE;
        }
        else
        {
            pageremain = NumByteToWrite;
        }
    }
}

/*Write with built-in sector erase (read-modify-write), auto page split.
W25QXX_BUFFER (SRAM_L) holds one 4KB sector during the update*/
void W25QXX_Write(uint8_t* pBuffer, uint32_t WriteAddr, uint16_t NumByteToWrite)
{
    uint32_t secpos = WriteAddr / W25QXX_SECTOR_SIZE;
    uint16_t secoff = (uint16_t)(WriteAddr % W25QXX_SECTOR_SIZE);
    uint16_t secremain = (uint16_t)(W25QXX_SECTOR_SIZE - secoff);
    uint16_t i;

    if(NumByteToWrite <= secremain)
    {
        secremain = NumByteToWrite;
    }

    while(1)
    {
        uint8_t need_erase = 0U;

        W25QXX_Read(W25QXX_BUFFER, secpos * W25QXX_SECTOR_SIZE, W25QXX_SECTOR_SIZE);
        for(i = 0U; i < secremain; i++)
        {
            if(W25QXX_BUFFER[secoff + i] != 0xFFU)
            {
                need_erase = 1U;
                break;
            }
        }

        if(need_erase == 1U)
        {
            W25QXX_Erase_Sector(secpos);
            for(i = 0U; i < secremain; i++)
            {
                W25QXX_BUFFER[secoff + i] = pBuffer[i];
            }
            W25QXX_Write_NoCheck(W25QXX_BUFFER, secpos * W25QXX_SECTOR_SIZE, W25QXX_SECTOR_SIZE);
        }
        else
        {
            W25QXX_Write_NoCheck(pBuffer, WriteAddr, secremain);
        }

        if(NumByteToWrite == secremain)
        {
            break;
        }
        secpos++;
        secoff = 0U;
        pBuffer += secremain;
        WriteAddr += secremain;
        NumByteToWrite = (uint16_t)(NumByteToWrite - secremain);
        if(NumByteToWrite > W25QXX_SECTOR_SIZE)
        {
            secremain = W25QXX_SECTOR_SIZE;
        }
        else
        {
            secremain = NumByteToWrite;
        }
    }
}

/*Erase one 4KB sector. Dst_Addr is the sector number (0..2047 on W25Q64),
the byte address is Dst_Addr * 4096. Sector erase takes up to 400ms*/
void W25QXX_Erase_Sector(uint32_t Dst_Addr)
{
    uint32_t addr = Dst_Addr * W25QXX_SECTOR_SIZE;

    W25QXX_Write_Enable();
    W25QXX_Wait_Busy();

    W25QXX_SpiTxBuf[0] = W25X_SectorErase;
    W25QXX_SpiTxBuf[1] = (Spi_DataBufferType)(addr >> 16);
    W25QXX_SpiTxBuf[2] = (Spi_DataBufferType)(addr >> 8);
    W25QXX_SpiTxBuf[3] = (Spi_DataBufferType)addr;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, W25QXX_SpiTxBuf, NULL_PTR, 4);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);

    W25QXX_Wait_Busy();
}

/*Erase the whole chip (very long, seconds). Kept for completeness, the
App test uses sector erase only*/
void W25QXX_Erase_Chip(void)
{
    Spi_DataBufferType tx = W25X_ChipErase;

    W25QXX_Write_Enable();
    W25QXX_Wait_Busy();
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, &tx, NULL_PTR, 1);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
    W25QXX_Wait_Busy();
}

/*Power down / wake up (W25Qxx needs ~3us setup around the commands;
the Spi transaction itself covers far more than that)*/
void W25QXX_PowerDown(void)
{
    Spi_DataBufferType tx = W25X_PowerDown;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, &tx, NULL_PTR, 1);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

void W25QXX_WAKEUP(void)
{
    Spi_DataBufferType tx = W25X_ReleasePowerDown;
    Spi_SetupEB(SpiConf_SpiChannel_SpiChannel_0, &tx, NULL_PTR, 1);
    Spi_SyncTransmit(SpiConf_SpiSequence_SpiSequence_0);
}

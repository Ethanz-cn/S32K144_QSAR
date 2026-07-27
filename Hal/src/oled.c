/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: oled.c
 * Author: Ethan_z
 * CreateDate: 2026-07-14 19:57:14
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "oled.h"
#include "font.h"
#include "CDD_I2c.h"

uint8_t I2c_result = 0;

uint8_t OLED_I2C_Send(uint8_t slave_addr_7bit, uint8_t *data, uint16_t len)
{
    I2c_RequestType req = {0};
    req.SlaveAddress = slave_addr_7bit << 1;
    req.b10BitsSlaveAddressSize = FALSE;
    req.bHighSpeedMode = FALSE;
    req.bExpectNack = FALSE;
    req.bRepeatedStart = FALSE;
    req.u16BufferSize = len;
    req.eDataDirection = I2C_SEND_DATA;
    req.pDataBuffer = data;
    return I2c_SyncTransmit(I2cConf_I2cChannel_I2cChannel_0, &req);
}

void OLED_WrCmd(unsigned char cmd)
{
    uint8_t tx_buf[2] = {0x00, cmd};
    I2c_result = OLED_I2C_Send(0x3C, tx_buf, 2);
}

void OLED_WrDat(unsigned char dat)
{
    uint8_t tx_buf[2] = {0x40, dat};
    I2c_result = OLED_I2C_Send(0x3C, tx_buf, 2);
}

void OLED_Set_Pos(unsigned char x, unsigned char y)
{
    OLED_WrCmd(0xb0+y);
    OLED_WrCmd(((x&0xf0)>>4)|0x10);
    OLED_WrCmd((x&0x0f)|0x01);
}

void OLED_Fill(unsigned char bmp_dat)
{
    unsigned char y,x;
    for(y=0;y<8;y++)
    {
        OLED_WrCmd(0xb0+y);
        OLED_WrCmd(0x01);
        OLED_WrCmd(0x10);
        for(x=0;x<X_WIDTH;x++)
        OLED_WrDat(bmp_dat);
    }
}

void OLED_Clear(void)
{
    uint8_t i,n;
    for(i=0;i<8;i++)
    {
        OLED_WrCmd (0xb0+i);    
        OLED_WrCmd (0x00);      
        OLED_WrCmd (0x10);      
        for(n=0;n<128;n++)OLED_WrDat(0);
    } 
}

void LCD_P6x8Char(unsigned char x,unsigned char  y,unsigned char ucData)
{
    unsigned char i, ucDataTmp;
    ucDataTmp = ucData-32;
    if(x > 126)
    {
        x= 0;
        y++;
    }
    OLED_Set_Pos(x, y);
    for(i = 0; i < 6; i++)
    {
        OLED_WrDat(F6x8[ucDataTmp][i]);
    }

}

void LCD_P6x8Str(unsigned char x,unsigned char  y,unsigned char ch[])
{
    unsigned char c=0,i=0,j=0;
    while (ch[j]!='\0')
    {
        c =ch[j]-32;
        if(x>126){x=0;y++;}
        OLED_Set_Pos(x,y);
        for(i=0;i<6;i++)
        OLED_WrDat(F6x8[c][i]);

        x+=6;
        j++;
    }
}

void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t Char_Size,uint8_t mode)
{
    unsigned char c=0,i=0;
    c=chr-' ';
    if(x>Max_Column-1){x=0;y=y+2;}
    if(Char_Size ==16)
        {
        OLED_Set_Pos(x,y);
        for(i=0;i<8;i++)
            if(mode == 0)
            {
                OLED_WrDat(F8X16[c*16+i]);
            }
            else if(mode == 1)
            {
                OLED_WrDat(~F8X16[c*16+i]);
            }
        OLED_Set_Pos(x,y+1);
        for(i=0;i<8;i++)
            if(mode == 0)
            {
                OLED_WrDat(F8X16[c*16+i+8]);
            }
            else if(mode == 1)
            {
                OLED_WrDat(~F8X16[c*16+i+8]);
            }
        }
        else {
            OLED_Set_Pos(x,y);
            for(i=0;i<6;i++)

                if(mode == 0)
            {
                OLED_WrDat(F6x8[c][i]);
            }
            else if(mode == 1)
            {
                OLED_WrDat(~F6x8[c][i]);
            }

        }
}


void oled_init(void)
{
    OLED_WrCmd(0xae);//--turn off oled panel
    OLED_WrCmd(0x00);//---set low column address
    OLED_WrCmd(0x10);//---set high column address
    OLED_WrCmd(0x40);//--set start line address  Set Mapping RAM Display Start Line (0x00~0x3F)
    OLED_WrCmd(0x81);//--set contrast control registerjn
    OLED_WrCmd(Brightness); // Set SEG Output Current Brightness
    OLED_WrCmd(0xa1);//--Set SEG/Column Mapping     
    OLED_WrCmd(0xc8);//Set COM/Row Scan Direction   
    OLED_WrCmd(0xa6);//--set normal display
    OLED_WrCmd(0xa8);//--set multiplex ratio(1 to 64)
    OLED_WrCmd(0x3f);//--1/64 duty
    OLED_WrCmd(0xd3);//-set display offset	Shift Mapping RAM Counter (0x00~0x3F)
    OLED_WrCmd(0x00);//-not offset
    OLED_WrCmd(0xd5);//--set display clock divide ratio/oscillator frequency
    OLED_WrCmd(0x80);//--set divide ratio, Set Clock as 100 Frames/Sec
    OLED_WrCmd(0xd9);//--set pre-charge period
    OLED_WrCmd(0xf1);//Set Pre-Charge as 15 Clocks & Discharge as 1 Clock
    OLED_WrCmd(0xda);//--set com pins hardware configuration
    OLED_WrCmd(0x12);
    OLED_WrCmd(0xdb);//--set vcomh
    OLED_WrCmd(0x40);//Set VCOM Deselect Level
    OLED_WrCmd(0x20);//-Set Page Addressing Mode (0x00/0x01/0x02)
    OLED_WrCmd(0x02);//
    OLED_WrCmd(0x8d);//--set Charge Pump enable/disable
    OLED_WrCmd(0x14);//--set(0x10) disable
    OLED_WrCmd(0xa4);// Disable Entire Display On (0xa4/0xa5)
    OLED_WrCmd(0xa6);// Disable Inverse Display On (0xa6/a7)
    OLED_WrCmd(0xaf);//--turn on oled panel
    OLED_Fill(0x00);
    OLED_Set_Pos(0,0);
}

void oled_show_string(uint8_t x,uint8_t y,uint8_t *chr,uint8_t Char_Size,uint8_t MODE)
{
    unsigned char j=0;
    while (chr[j]!='\0')
    {	 OLED_ShowChar(x,y,chr[j],Char_Size,MODE);
            x+=8;
        if(x>120){x=0;y+=2;}
            j++;
    }
}
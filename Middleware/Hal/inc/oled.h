/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Hal
 * FileName: oled.h
 * Author: Ethan_z
 * CreateDate: 2026-07-14 19:57:51
 * Description: 
 *-----------------------------------------------------------------------------
 */

#ifndef OLED_H
#define OLED_H

/*platform include*/
#include "typedefs.h"

#define XLevelL  	0x00
#define XLevelH  	0x10
#define XLevel          ((XLevelH&0x0F)*16+XLevelL)
#define Max_Column 	128
#define Max_Row  	64
#define Brightness 	0xCF
#define X_WIDTH 	128
#define Y_WIDTH 	64

uint8_t OLED_I2C_Send(uint8_t slave_addr_7bit, uint8_t *data, uint16_t len);
void OLED_WrCmd(unsigned char cmd);
void OLED_WrDat(unsigned char dat);
void OLED_Set_Pos(unsigned char x, unsigned char y);
void OLED_Fill(unsigned char bmp_dat);
void OLED_Clear(void);
void LCD_P6x8Char(unsigned char x,unsigned char  y,unsigned char ucData);
void LCD_P6x8Str(unsigned char x,unsigned char  y,unsigned char ch[]);
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t Char_Size,uint8_t mode);
void oled_init(void);
void oled_show_string(uint8_t x,uint8_t y,uint8_t *chr,uint8_t Char_Size,uint8_t MODE);


#endif
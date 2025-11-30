

//  CAU HÌNH CHIP  
#pragma config FOSC = HS, WDTE = OFF, PWRTE = OFF, BOREN = OFF, LVP = OFF, CPD = OFF, WRT = OFF, CP = OFF

#include <xc.h>
#include <stdio.h>  // Cho hàm sprintf
#include <stdlib.h> // Cho hàm abs

#define _XTAL_FREQ 20000000 // Khai báo tan so 20MHz

//  CAU HÌNH DIA CHI I2C 
#define DS3231_ADDR 0xD0 
#define OLED_ADDR 0x78   

#define OLED_CMD_MODE 0x00
#define OLED_DAT_MODE 0x40

//  BANG FONT CHU  =================
const unsigned char SimpleFont[][5]={{0x00,0x00,0x00,0x00,0x00},
{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},
{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1C,0x22,0x41,0x00},
{0x00,0x41,0x22,0x1C,0x00},{0x08,0x2A,0x1C,0x2A,0x08},{0x08,0x08,0x3E,0x08,0x08},{0x00,0x50,0x30,0x00,0x00},
{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},
{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},
{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},{0x00,0x08,0x14,0x22,0x41},
{0x14,0x14,0x14,0x14,0x14},{0x41,0x22,0x14,0x08,0x00},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},
{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x01,0x01},{0x3E,0x41,0x41,0x51,0x32},{0x7F,0x08,0x08,0x08,0x7F},
{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
{0x7F,0x02,0x04,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},
{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x7F,0x20,0x18,0x20,0x7F},{0x63,0x14,0x08,0x14,0x63},
{0x03,0x04,0x78,0x04,0x03},{0x61,0x51,0x49,0x45,0x43}};
const unsigned char DegreeChar[] = {0x06, 0x09, 0x09, 0x06, 0x00};
char buffer[20];
signed char temperature_msb;
unsigned char second, minute, hour, w_day, day, month, year, temperature_lsb;

//  CÁC HÀM GIAO TIEP I2C & OLED 
void I2C_Init(void) { TRISC3=1; TRISC4=1; SSPCON=0b00101000; SSPCON2=0; SSPADD=49; SSPSTAT=0b10000000; }
void I2C_Wait(void) { while ((SSPCON2 & 0x1F) || (SSPSTAT & 0x04)); }
void I2C_Start(void) { I2C_Wait(); SEN=1; }
void I2C_RepeatedStart(void) { I2C_Wait(); RSEN=1; }
void I2C_Stop(void) { I2C_Wait(); PEN=1; }
void I2C_Write(unsigned char data) { I2C_Wait(); SSPBUF=data; }
unsigned char I2C_Read(unsigned char ack) { unsigned char temp; I2C_Wait(); RCEN=1; I2C_Wait(); temp=SSPBUF; I2C_Wait(); 
ACKDT=(ack?0:1); ACKEN=1; return temp; }
void OLED_SendByte(unsigned char byte, unsigned char mode) { I2C_Start(); I2C_Write(OLED_ADDR); I2C_Write(mode); I2C_Write(byte); I2C_Stop(); }
#define OLED_Cmd(c) OLED_SendByte(c, OLED_CMD_MODE)
#define OLED_Data(d) OLED_SendByte(d, OLED_DAT_MODE)
void OLED_Init(void) { __delay_ms(100); OLED_Cmd(0xAE); OLED_Cmd(0x20); OLED_Cmd(0x00); OLED_Cmd(0xB0); OLED_Cmd(0xC8); OLED_Cmd(0x00); OLED_Cmd(0x10); 
OLED_Cmd(0x40); OLED_Cmd(0x81); OLED_Cmd(0xFF); OLED_Cmd(0xA1); OLED_Cmd(0xA6); OLED_Cmd(0xA8); OLED_Cmd(0x3F); OLED_Cmd(0xA4); 
OLED_Cmd(0xD3); OLED_Cmd(0x00); OLED_Cmd(0xD5); OLED_Cmd(0xF0); OLED_Cmd(0xD9); OLED_Cmd(0x22); OLED_Cmd(0xDA); OLED_Cmd(0x12); 
OLED_Cmd(0xDB); OLED_Cmd(0x20); OLED_Cmd(0x8D); OLED_Cmd(0x14); OLED_Cmd(0xAF); }
void OLED_Clear(void) { for(int i=0; i<8; i++) { OLED_Cmd(0xB0+i); OLED_Cmd(0x00); OLED_Cmd(0x10); for(int j=0; j<128; j++) OLED_Data(0x00); }}
void OLED_SetCursor(unsigned char x, unsigned char y) { OLED_Cmd(0xB0+y); OLED_Cmd(((x&0xF0)>>4)|0x10); OLED_Cmd((x&0x0F)); }
void OLED_PutChar(char ch) { if(ch<32||ch>90)ch=32; for(int i=0;i<5;i++) OLED_Data(SimpleFont[ch-32][i]); OLED_Data(0x00); }
void OLED_PutString(char *s) { while(*s) OLED_PutChar(*s++); }
void OLED_PutDegree(void) { for(int i=0;i<5;i++) OLED_Data(DegreeChar[i]); OLED_Data(0x00); }
unsigned char BCDtoDecimal(unsigned char bcd) { return ((bcd >> 4) * 10) + (bcd & 0x0F); }
unsigned char DecimalToBCD(unsigned char decimal) { return ((decimal / 10) << 4) + (decimal % 10); }

// HÀM CÀI DAT GIO CHO DS3231 
void Set_DS3231_Time(unsigned char sec, unsigned char min, unsigned char hr, unsigned char day_week, unsigned char d, unsigned char mon, unsigned char yr) {
    I2C_Start(); I2C_Write(DS3231_ADDR); I2C_Write(0x00);
    I2C_Write(DecimalToBCD(sec)); I2C_Write(DecimalToBCD(min)); I2C_Write(DecimalToBCD(hr));
    I2C_Write(DecimalToBCD(day_week)); I2C_Write(DecimalToBCD(d)); I2C_Write(DecimalToBCD(mon)); I2C_Write(DecimalToBCD(yr));
    I2C_Stop();
}

//  HÀM HIEN THI 
void Display_All(void) {
    // Hien thi ten nhom hàng trên cùng (Hàng 0)
    OLED_SetCursor(20, 0); OLED_PutString("NHOM 9 TKHTN");
    
    // Hien thi Nhiet do (Hàng 2)
    OLED_SetCursor(10, 2); OLED_PutString("NHIET DO: ");
    if(temperature_msb < 0) { OLED_PutChar('-'); temperature_msb = abs(temperature_msb); } else OLED_PutChar(' ');
    sprintf(buffer, "%02u.", temperature_msb); OLED_PutString(buffer);
    temperature_lsb >>= 6; if (temperature_lsb == 0) OLED_PutString("00"); else if (temperature_lsb == 1) OLED_PutString("25"); 
    else if (temperature_lsb == 2) OLED_PutString("50"); else OLED_PutString("75"); OLED_PutDegree(); OLED_PutChar('C');
    
    // Hien thi Thu (Hàng 4)
    OLED_SetCursor(30, 4); switch(w_day) { case 1: OLED_PutString("CHU NHAT "); break; case 2: OLED_PutString("THU HAI  "); 
    break; case 3: OLED_PutString("THU BA   "); 
    break; case 4: OLED_PutString("THU TU   "); break; case 5: OLED_PutString("THU NAM  "); break; case 6: OLED_PutString("THU SAU  "); 
    break; default: OLED_PutString("THU BAY  "); }
    
    // Hien thi Ngày/Tháng/N?m (Hàng 6)
    sprintf(buffer, "%02u/%02u/20%02u", day, month, year); OLED_SetCursor(25, 6); OLED_PutString(buffer);
    
    // Hien thi Gi?:Phút:Giây (Hàng 7)
    sprintf(buffer, "%02u:%02u:%02u", hour, minute, second); OLED_SetCursor(30, 7); OLED_PutString(buffer);
}

//  CH??NG TRÌNH CHÍNH 
void main(void) {
    I2C_Init(); __delay_ms(100); OLED_Init(); __delay_ms(100); OLED_Clear();
    OLED_SetCursor(0, 0); OLED_PutString("DANG CAI DAT GIO...");

    // DONG NAY MO KHOA CAI DAT GIO  
    //Set_DS3231_Time(00, 46, 00, 7, 29, 11, 25); 

    
    __delay_ms(1000); OLED_Clear();

    while (1) {
        // HIEN THI 
        I2C_Start(); I2C_Write(DS3231_ADDR); I2C_Write(0x00); I2C_RepeatedStart(); I2C_Write(DS3231_ADDR | 0x01);
        second = BCDtoDecimal(I2C_Read(1)); minute = BCDtoDecimal(I2C_Read(1)); hour = BCDtoDecimal(I2C_Read(1)); 
        w_day = BCDtoDecimal(I2C_Read(1)); day = BCDtoDecimal(I2C_Read(1)); month = BCDtoDecimal(I2C_Read(1)); year = BCDtoDecimal(I2C_Read(0)); I2C_Stop();
        I2C_Start(); I2C_Write(DS3231_ADDR); I2C_Write(0x11); I2C_RepeatedStart(); I2C_Write(DS3231_ADDR | 0x01);
        temperature_msb = I2C_Read(1); temperature_lsb = I2C_Read(0); I2C_Stop();
        
        Display_All();
        __delay_ms(1000); 
    }
}
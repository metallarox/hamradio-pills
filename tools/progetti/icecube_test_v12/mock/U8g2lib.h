#pragma once
extern "C" {
#include "u8g2.h"
}
struct U8G2_SSD1309_128X64_NONAME0_F_HW_I2C{ u8g2_t u; int frames=0;
 U8G2_SSD1309_128X64_NONAME0_F_HW_I2C(const u8g2_cb_t*r,int=0,int=0,int=0){u8g2_Setup_ssd1309_i2c_128x64_noname0_f(&u,r,u8x8_dummy_cb,u8x8_dummy_cb);}
 void setI2CAddress(int){} void setBusClock(int){} void begin(){u8g2_InitDisplay(&u);} void enableUTF8Print(){}
 void setFont(const uint8_t*f){u8g2_SetFont(&u,f);} int getUTF8Width(const char*s){return u8g2_GetUTF8Width(&u,s);} void drawUTF8(int x,int y,const char*s){
   int w=getUTF8Width(s); if(x<0||x+w>129||y>64) printf("  FUORI SCHERMO: '%s' x=%d w=%d y=%d\n",s,x,w,y); u8g2_DrawUTF8(&u,x,y,s);}
 void drawBox(int x,int y,int w,int h){u8g2_DrawBox(&u,x,y,w,h);} void drawFrame(int x,int y,int w,int h){u8g2_DrawFrame(&u,x,y,w,h);} void drawHLine(int x,int y,int w){u8g2_DrawHLine(&u,x,y,w);} void drawLine(int a,int b,int c,int d){u8g2_DrawLine(&u,a,b,c,d);}
 void setDrawColor(int c){u8g2_SetDrawColor(&u,c);} void clearBuffer(){u8g2_ClearBuffer(&u);} void sendBuffer(){frames++;} const uint8_t*buf(){return u8g2_GetBufferPtr(&u);} };
#define U8X8_PIN_NONE 255

// Stessa libreria grafica e stessi font della scheda; al posto dell'I2C la schermata finisce in un buffer.
#pragma once
#include "u8g2.h"
void oledFrame(const uint8_t *);
#define U8X8_PIN_NONE 255
extern "C" uint8_t u8x8_dummy_cb(u8x8_t *, uint8_t, uint8_t, void *);
struct U8G2_SSD1306_128X64_NONAME_F_HW_I2C { u8g2_t u;
  U8G2_SSD1306_128X64_NONAME_F_HW_I2C(const u8g2_cb_t *r, int) { u8g2_Setup_ssd1306_i2c_128x64_noname_f(&u, r, u8x8_dummy_cb, u8x8_dummy_cb); }
  void setBusClock(uint32_t) {} void begin() { u8g2_InitDisplay(&u); u8g2_ClearDisplay(&u); u8g2_SetPowerSave(&u, 0); }
  void clearBuffer() { u8g2_ClearBuffer(&u); } void setFont(const uint8_t *f) { u8g2_SetFont(&u, f); } int getStrWidth(const char *s) { return u8g2_GetStrWidth(&u, s); }
  void drawStr(int x, int y, const char *s) { u8g2_DrawStr(&u, x, y, s); } void drawBox(int x, int y, int w, int h) { u8g2_DrawBox(&u, x, y, w, h); } void drawFrame(int x, int y, int w, int h) { u8g2_DrawFrame(&u, x, y, w, h); }
  void sendBuffer() { oledFrame(u8g2_GetBufferPtr(&u)); } };

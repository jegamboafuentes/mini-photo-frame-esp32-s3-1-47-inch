#pragma once

#include <Arduino.h>

// Simple 5x7 text + fill for config screen
void LCD_FillScreen(uint16_t color);
void LCD_DrawString(uint16_t x, uint16_t y, const char *text, uint16_t color, uint16_t bg, uint8_t scale);
void LCD_ShowConfigScreen(const char *ssid, const char *ip);

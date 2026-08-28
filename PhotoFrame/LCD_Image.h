#pragma once

#include <PNGdec.h>
#include "SD_Card.h"
#include "Display_ST7789.h"

#define BOOT_KEY_PIN     0
#define MAX_IMAGE_WIDTH   320 // Allow 320-wide PNGs (e.g. 320x172)

extern bool RANDOM_ORDER;
extern uint16_t Image_CNT;
extern uint16_t Now_Image;

void Search_Image(const char* directory, const char* fileExtension);
void Show_Image(const char * filePath);
void Display_Image(const char* directory, const char* fileExtension, uint16_t ID);
void Image_Next(const char* directory, const char* fileExtension);
void Image_Next_Loop(const char* directory, const char* fileExtension,uint32_t NextTime);
uint16_t Pick_Next_Image_Index(void);
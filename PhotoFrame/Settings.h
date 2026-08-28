#pragma once

#include <Arduino.h>

struct FrameSettings {
  uint16_t slideSeconds;   // 1–120
  bool randomOrder;
  uint8_t ledIntensity;    // 0–100
  bool ledRandomColor;
  uint8_t ledR;
  uint8_t ledG;
  uint8_t ledB;
};

void Settings_Load(void);
void Settings_Save(void);
FrameSettings &Settings_Get(void);
uint32_t Settings_GetSlideIntervalMs(void);
void Settings_ApplyDefaults(void);

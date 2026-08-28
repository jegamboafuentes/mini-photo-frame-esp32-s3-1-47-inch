#pragma once

#include <Arduino.h>

#define WIFI_AP_SSID     "esp32 mini frame"
#define BOOT_HOLD_MS     3000

bool WebConfig_IsActive(void);
void WebConfig_Enter(void);
void WebConfig_Exit(void);
void WebConfig_Loop(void);
void BootButton_Init(void);
void BootButton_Update(void);

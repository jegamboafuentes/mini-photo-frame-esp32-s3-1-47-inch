#pragma once
#include "Arduino.h"

#define PIN_NEOPIXEL 38

void Set_Color(uint8_t Red,uint8_t Green,uint8_t Blue);                 // Set RGB bead color
void RGB_Lamp_Loop(uint16_t Waiting);                                   // The lamp beads change color in cycles
void Set_Random_Color(void);                                            // One static random color
void Apply_Photo_Led_Color(void);                                     // Apply settings (random or fixed + intensity)
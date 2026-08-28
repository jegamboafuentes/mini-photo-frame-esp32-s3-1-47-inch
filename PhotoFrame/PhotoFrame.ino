/**
 * Photo Frame — based on Waveshare ESP32-S3-LCD-1.47 LCD_Image demo
 * Shows root-directory .png files from the TF card every 5 seconds.
 * RGB LED holds one random static color per photo.
 *
 * Board: Waveshare ESP32-S3-LCD-1.47
 *   USB CDC On Boot: Enabled
 */

#include "SD_Card.h"
#include "Display_ST7789.h"
#include "LCD_Image.h"
#include "RGB_lamp.h"

// Image_Next_Loop ticks once per loop; with delay(5) → 1000 ≈ 5 seconds
static const uint32_t SLIDE_TICKS = 1000;

// true  = shuffle photos (no immediate repeat when possible)
// false = play in SD directory order
bool RANDOM_ORDER = true;

void setup()
{
  Serial.begin(115200);
  delay(200);
  Serial.println("PhotoFrame (Waveshare LCD_Image)");
  Serial.printf("RANDOM_ORDER = %s\n", RANDOM_ORDER ? "true" : "false");

  randomSeed(esp_random());

  Flash_test();
  SD_Init();
  LCD_Init();
  Set_Backlight(90);

  // First photo: random index if enabled, otherwise start at 0
  Search_Image("/", ".png");
  if (Image_CNT == 0) {
    Serial.println("No PNGs found");
    return;
  }
  Now_Image = RANDOM_ORDER ? (uint16_t)random(0, Image_CNT) : 0;
  Display_Image("/", ".png", Now_Image);
}

void loop()
{
  Image_Next_Loop("/", ".png", SLIDE_TICKS);
  delay(5);
}

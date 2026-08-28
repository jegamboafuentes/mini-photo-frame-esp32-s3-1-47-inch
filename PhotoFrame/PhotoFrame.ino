/**
 * Mini Photo Frame — Waveshare ESP32-S3-LCD-1.47
 *
 * Slideshow from SD card + WiFi config portal.
 * Hold BOOT button 3 seconds to open settings / upload page.
 *
 * WiFi AP:  MiniPhotoFrame  /  password: photoframe
 * Web UI:   http://192.168.4.1
 */

#include "SD_Card.h"
#include "Display_ST7789.h"
#include "LCD_Image.h"
#include "RGB_lamp.h"
#include "Settings.h"
#include "WebConfig.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nMini Photo Frame");
  Serial.println("Hold BOOT 3s for WiFi config");
  Serial.println("  WiFi: esp32 mini frame (no password)");
  Serial.println("  URL:  http://192.168.4.1");

  randomSeed(esp_random());
  Settings_Load();
  BootButton_Init();

  Flash_test();
  SD_Init();
  LCD_Init();
  Set_Backlight(90);

  Search_Image("/", ".png");
  if (Image_CNT == 0) {
    Serial.println("No PNGs on SD — use WiFi upload (hold BOOT 3s)");
    Apply_Photo_Led_Color();
  } else {
    FrameSettings &s = Settings_Get();
    Now_Image = s.randomOrder ? (uint16_t)random(0, Image_CNT) : 0;
    Display_Image("/", ".png", Now_Image);
    Image_Slideshow_ResetTimer();
  }
}

void loop() {
  BootButton_Update();
  WebConfig_Loop();

  if (!WebConfig_IsActive()) {
    Image_Slideshow_Tick("/", ".png");
  }

  delay(5);
}

#include "Settings.h"
#include <Preferences.h>

static Preferences prefs;
static FrameSettings cfg;
static bool loaded = false;

void Settings_ApplyDefaults(void) {
  cfg.slideSeconds = 5;
  cfg.randomOrder = true;
  cfg.ledIntensity = 80;
  cfg.ledRandomColor = true;
  cfg.ledR = 200;
  cfg.ledG = 120;
  cfg.ledB = 255;
}

void Settings_Load(void) {
  if (loaded) {
    return;
  }
  Settings_ApplyDefaults();
  if (!prefs.begin("photofrm", true)) {
    loaded = true;
    return;
  }
  cfg.slideSeconds = prefs.getUShort("slideSec", cfg.slideSeconds);
  cfg.randomOrder = prefs.getBool("random", cfg.randomOrder);
  cfg.ledIntensity = prefs.getUChar("ledInt", cfg.ledIntensity);
  cfg.ledRandomColor = prefs.getBool("ledRand", cfg.ledRandomColor);
  cfg.ledR = prefs.getUChar("ledR", cfg.ledR);
  cfg.ledG = prefs.getUChar("ledG", cfg.ledG);
  cfg.ledB = prefs.getUChar("ledB", cfg.ledB);
  prefs.end();
  if (cfg.slideSeconds < 1) {
    cfg.slideSeconds = 1;
  }
  if (cfg.slideSeconds > 120) {
    cfg.slideSeconds = 120;
  }
  if (cfg.ledIntensity > 100) {
    cfg.ledIntensity = 100;
  }
  loaded = true;
}

void Settings_Save(void) {
  if (cfg.slideSeconds < 1) {
    cfg.slideSeconds = 1;
  }
  if (cfg.slideSeconds > 120) {
    cfg.slideSeconds = 120;
  }
  if (cfg.ledIntensity > 100) {
    cfg.ledIntensity = 100;
  }
  if (!prefs.begin("photofrm", false)) {
    return;
  }
  prefs.putUShort("slideSec", cfg.slideSeconds);
  prefs.putBool("random", cfg.randomOrder);
  prefs.putUChar("ledInt", cfg.ledIntensity);
  prefs.putBool("ledRand", cfg.ledRandomColor);
  prefs.putUChar("ledR", cfg.ledR);
  prefs.putUChar("ledG", cfg.ledG);
  prefs.putUChar("ledB", cfg.ledB);
  prefs.end();
}

FrameSettings &Settings_Get(void) {
  if (!loaded) {
    Settings_Load();
  }
  return cfg;
}

uint32_t Settings_GetSlideIntervalMs(void) {
  return (uint32_t)Settings_Get().slideSeconds * 1000UL;
}

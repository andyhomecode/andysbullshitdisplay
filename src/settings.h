#pragma once
// The settings that can change while the display is running. They start out
// as config.h says; code should read them from here, not from config.h. (One
// day a web page will change them. For now, nothing does.)
#include <stdint.h>
#include "config.h"

struct Settings {
  uint8_t brightness     = BRIGHTNESS;
  uint8_t nightStartHour = NIGHT_START_HOUR;
  uint8_t nightEndHour   = NIGHT_END_HOUR;
  uint8_t feedsPerCycle  = RANDOM_FEEDS_PER_CYCLE;
  float   quakeMinMag    = EQ_MIN_MAG;
  float   auroraMinKp    = AURORA_KP;
  float   uvMin          = UV_SHOW_MIN;
  bool    showRetirement = SHOW_RETIREMENT;
  bool    showGta        = SHOW_GTA;
  bool    showChristmas  = SHOW_CHRISTMAS;
  bool    showNewYear    = SHOW_NEW_YEAR;
};
extern Settings settings;

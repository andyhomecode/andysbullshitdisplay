#include "feeds/feed.h"

//  ____              _   _       ____       _
// / ___|  ___  _   _| |_| |__   |  _ \ ___ | | ___
// \___ \ / _ \| | | | __| '_ \  | |_) / _ \| |/ _ \ .
//  ___) | (_) | |_| | |_| | | | |  __/ (_) | |  __/
// |____/ \___/ \__,_|\__|_| |_| |_|   \___/|_|\___|
//
// Temperature and wind chill at the South Pole, via Open-Meteo.
#define POLE_URL        "https://api.open-meteo.com/v1/forecast?latitude=-90&longitude=0&current=temperature_2m,apparent_temperature&temperature_unit=fahrenheit"
#define POLE_REFETCH_MS 1800000  // 30 min

static float g_poleF = -1000, g_poleFeelsF = -1000;  // -1000 = no reading yet

static void fetchPole() {
  JsonDocument doc;
  if (!fetchJson({"POLE", POLE_URL}, doc)) return;
  g_poleF      = doc["current"]["temperature_2m"] | g_poleF;
  g_poleFeelsF = doc["current"]["apparent_temperature"] | g_poleFeelsF;
  Serial.printf("POLE: %.1fF, feels %.1fF\n", g_poleF, g_poleFeelsF);
}

// S. POLE, "-10F", "FEELS -22F".
static bool showPole(long) {
  if (g_poleF <= -1000) return false;
  showHeader(center8(foldDots("S. POLE")));
  showFrame(center8(String((int)roundf(g_poleF)) + "F"), 2500);
  if (g_poleFeelsF > -1000) showFadeFrame(String("FEELS ") + (int)roundf(g_poleFeelsF) + "F", 2000);
  return true;
}

const Feed southPoleFeed = {"south pole", showPole, [] { return g_poleF > -1000; }, fetchPole, POLE_REFETCH_MS};

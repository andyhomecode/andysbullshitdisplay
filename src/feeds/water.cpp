#include "feeds/feed.h"

// __        __    _
// \ \      / /_ _| |_ ___ _ __
//  \ \ /\ / / _` | __/ _ \ '__|
//   \ V  V / (_| | ||  __/ |
//    \_/\_/ \__,_|\__\___|_|
//
// Harbor water temperature at The Battery -- same NOAA CO-OPS API and station
// as the tide feed, product=water_temperature, ~150 bytes.
#define WATER_URL        "https://api.tidesandcurrents.noaa.gov/api/prod/datagetter?product=water_temperature&station=" NOAA_STATION "&date=latest&units=english&time_zone=lst_ldt&format=json"
#define WATER_REFETCH_MS 1800000      // 30 min

static float g_waterF = -1000;  // -1000 = no reading yet

static void fetchWater() {
  JsonDocument doc;
  if (!fetchJson({"WATER", WATER_URL}, doc)) return;
  const char *v = doc["data"][0]["v"] | "";  // a string: "66.6"
  if (v[0]) g_waterF = atof(v);              // a bad reading keeps the last one
  Serial.printf("WATER: %s\n", v[0] ? v : "(none)");
}

static bool showWater(long) {
  if (g_waterF < -100) return false;
  showHeader("Water");
  char frame[12];
  snprintf(frame, sizeof(frame), "%dF", (int)roundf(g_waterF));
  showFrame(frame, 1500);
  return true;
}

const Feed waterFeed = {"water", showWater, [] { return g_waterF > -100; }, fetchWater, WATER_REFETCH_MS};

#include "feeds/feed.h"

// __        __    _ _ _    _ _ _
// \ \      / /_ _| | | | _(_) | |
//  \ \ /\ / / _` | | | |/ / | | |
//   \ V  V / (_| | | |   <| | | |
//    \_/\_/ \__,_|_|_|_|\_\_|_|_|
//
// The Wallkill River just upstream of New Paltz, at USGS's Gardiner gauge:
// height and flow, from the same API as the well.
#define WALLKILL_URL        "https://api.waterdata.usgs.gov/ogcapi/v1/collections/latest-continuous/items?f=json&properties=time,value,parameter_code&skipGeometry=true&monitoring_location_id=" RIVER_SITE
#define WALLKILL_REFETCH_MS 1800000        // 30 min
#define WALLKILL_MAX_AGE_S  (24L * 3600)   // ignore a reading older than this

static float g_wallkillFt = -1, g_wallkillCfs = -1;  // -1 = no reading
static long  g_wallkillAt = 0;                       // UTC epoch

static void fetchWallkill() {
  JsonDocument doc;
  if (!fetchJson({"WALLKILL", WALLKILL_URL}, doc)) return;
  for (JsonObjectConst f : doc["features"].as<JsonArrayConst>()) {
    JsonObjectConst r = f["properties"];
    const char *v = r["value"] | "";
    if (!v[0]) continue;
    if (r["parameter_code"] == "00065") {
      g_wallkillFt = atof(v);
      g_wallkillAt = isoToEpoch(r["time"] | "");
    }
    if (r["parameter_code"] == "00060") g_wallkillCfs = atof(v);
  }
  Serial.printf("WALLKILL: %.2f ft, %.0f cfs\n", g_wallkillFt, g_wallkillCfs);
}

static bool hasWallkill() {
  return g_wallkillFt > -1 && (long)time(nullptr) - g_wallkillAt < WALLKILL_MAX_AGE_S;
}

// WALLKILL, "5.43 FT", "3350 CFS".
static bool showWallkill(long) {
  if (!hasWallkill()) return false;
  showHeader(center8(foldDots(RIVER_NAME)));
  char buf[16];
  snprintf(buf, sizeof(buf), "%.2f FT", g_wallkillFt);
  showFrame(center8(buf), 3000);
  if (g_wallkillCfs >= 0) {
    snprintf(buf, sizeof(buf), g_wallkillCfs < 10000 ? "%.0f CFS" : "%.0fCFS", g_wallkillCfs);
    showFrame(center8(buf), 3000);
  }
  return true;
}

const Feed riverFeed = {"wallkill", showWallkill, hasWallkill, fetchWallkill, WALLKILL_REFETCH_MS};

#include "feeds/feed.h"

//  ____              _              _
// / ___| _   _ _ __ | |_ __ ___   ___  ___| |_
// \___ \| | | | '_ \| '__/ __| / _ \/ __| __|
//  ___) | |_| | | | | | \__ \|  __/\__ \ |_
// |____/ \__,_|_| |_|_| |___/\___||___/\__|
//
// Sunrise/sunset via sunrise-sunset.org (free, no key) for home's coordinates.
// The feed's times come back UTC; display formatting converts to NY
// wall-clock via the TZ set up alongside NTP in setup().
#define SUN_URL         "https://api.sunrise-sunset.org/json?lat=" STR(HOME_LAT) "&lng=" STR(HOME_LON) "&formatted=0"
#define SUN_REFETCH_MS  21600000    // 6h -- the times only actually shift by seconds/day

struct SunTimes {
  long sunriseEpoch = 0;
  long sunsetEpoch  = 0;
  bool valid        = false;
};
static SunTimes g_sun;

static void fetchSunTimes() {
  JsonDocument filter;
  filter["results"]["sunrise"] = true;
  filter["results"]["sunset"]  = true;

  JsonDocument doc;
  if (!fetchJson({"SUN", SUN_URL}, doc, &filter)) return;

  g_sun.sunriseEpoch = isoToEpoch(doc["results"]["sunrise"] | "");
  g_sun.sunsetEpoch  = isoToEpoch(doc["results"]["sunset"]  | "");
  g_sun.valid        = g_sun.sunriseEpoch > 0 && g_sun.sunsetEpoch > 0;
  Serial.printf("SUN: rise %ld set %ld\n", g_sun.sunriseEpoch, g_sun.sunsetEpoch);
}

static bool showSunTimes(long) {
  if (!g_sun.valid) return false;
  showFrame("Sunrise", 1300);
  showFrame(hhmmAmPm(g_sun.sunriseEpoch), 1300);
  showFrame("Sunset", 1300);
  showFrame(hhmmAmPm(g_sun.sunsetEpoch), 1300);
  return true;
}

const Feed sunFeed = {"sun", showSunTimes, [] { return g_sun.valid; }, fetchSunTimes, SUN_REFETCH_MS};

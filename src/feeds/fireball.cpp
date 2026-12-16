#include "feeds/feed.h"

//  _____ _          _           _ _
// |  ___(_)_ __ ___| |__   __ _| | |
// | |_  | | '__/ _ \ '_ \ / _` | | |
// |  _| | | | |  __/ |_) | (_| | | |
// |_|   |_|_|  \___|_.__/ \__,_|_|_|
//
// The last big meteor to blow up in the atmosphere, as seen by US government
// sensors: JPL's fireball API, free, no key, ~300 bytes.
#define FIREBALL_URL        "https://ssd-api.jpl.nasa.gov/fireball.api?limit=1&req-loc=true"
#define FIREBALL_REFETCH_MS 21600000  // 6h

struct Fireball {
  String date;   // "2026-10-04 03:14:45" UTC
  float  kt = 0;  // impact energy; 0 = none known
  float  lat = 0, lon = 0;
};
static Fireball g_fireball;

static void fetchFireball() {
  JsonDocument doc;
  if (!fetchJson({"FIREBALL", FIREBALL_URL}, doc)) return;
  // [date, energy, impact-e, lat, lat-dir, lon, lon-dir, alt, vel], all strings
  JsonArrayConst d = doc["data"][0];
  if (d.isNull()) return;
  g_fireball.date = d[0] | "";
  g_fireball.kt   = atof(d[2] | "0");
  g_fireball.lat  = atof(d[3] | "0") * (d[4] == "S" ? -1 : 1);
  g_fireball.lon  = atof(d[5] | "0") * (d[6] == "W" ? -1 : 1);
  Serial.printf("FIREBALL: %s %.3f kt\n", g_fireball.date.c_str(), g_fireball.kt);
}

// FIREBALL, "0.18 KT", "9012 MI SW", "OCT 4".
static bool showFireball(long) {
  if (g_fireball.kt <= 0) return false;
  int y, m, d;
  if (sscanf(g_fireball.date.c_str(), "%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12) return false;
  static const char *const MONTHS[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                       "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  showHeader("FIREBALL");
  char buf[24];
  snprintf(buf, sizeof(buf), g_fireball.kt < 10 ? "%.2f KT" : "%.0f KT", g_fireball.kt);
  showFrame(center8(buf), 3000);
  snprintf(buf, sizeof(buf), "%d MI %s",
           (int)roundf(haversineKm(HOME_LAT, HOME_LON, g_fireball.lat, g_fireball.lon) * MI_PER_KM),
           compass8(bearingDeg(HOME_LAT, HOME_LON, g_fireball.lat, g_fireball.lon)));
  showFadeFrame(buf, 2000);
  showFrame(center8(String(MONTHS[m - 1]) + " " + d), 2000);
  return true;
}

const Feed fireballFeed = {"fireball", showFireball, [] { return g_fireball.kt > 0; }, fetchFireball, FIREBALL_REFETCH_MS};

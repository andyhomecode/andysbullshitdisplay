#include "feeds/feed.h"

// __     __
// \ \   / /__  _   _  __ _  __ _  ___ _ __
//  \ \ / / _ \| | | |/ _` |/ _` |/ _ \ '__|
//   \ V / (_) | |_| | (_| | (_| |  __/ |
//    \_/ \___/ \__, |\__,_|\__, |\___|_|
//              |___/       |___/
//
// Voyager 1's distance from Earth and how long its signal takes to get here,
// from JPL Horizons: free, no key, ~6 KB of text with the numbers on the line
// after $$SOE.
#define VOYAGER_URL "https://ssd.jpl.nasa.gov/api/horizons.api?format=text&COMMAND=%27-31%27&OBJ_DATA=%27NO%27&MAKE_EPHEM=%27YES%27&EPHEM_TYPE=%27OBSERVER%27&CENTER=%27500@399%27&STEP_SIZE=%271d%27&QUANTITIES=%2720,21%27&CSV_FORMAT=%27YES%27"
#define VOYAGER_REFETCH_MS 21600000  // 6h -- it gains a few light-seconds a day

static float g_voyagerAu = 0, g_voyagerLightMin = 0;  // 0 = unknown

static void fetchVoyager() {
  time_t now = time(nullptr);
  if (now < CLOCK_VALID) return;
  char from[12], to[12];
  struct tm t;
  gmtime_r(&now, &t);
  strftime(from, sizeof(from), "%Y-%m-%d", &t);
  now += 86400;
  gmtime_r(&now, &t);
  strftime(to, sizeof(to), "%Y-%m-%d", &t);

  String body;
  if (!fetchText({"VOYAGER", String(VOYAGER_URL "&START_TIME=%27") + from + "%27&STOP_TIME=%27" + to + "%27"}, body)) return;
  int at = body.indexOf("$$SOE");
  float au = 0, mins = 0;
  // " 2026-Dec-16 00:00, , , 173.448221247231, 13.7960835,  1442.52486917,"
  if (at < 0 || sscanf(body.c_str() + at + 5, " %*[^,],%*[^,],%*[^,],%f,%*f,%f", &au, &mins) != 2) {
    Serial.println("VOYAGER: no numbers");
    return;
  }
  g_voyagerAu       = au;
  g_voyagerLightMin = mins;
  Serial.printf("VOYAGER: %.2f AU, %.1f light-min\n", au, mins);
}

// VOYAGER1, "16.1B MI", "SIGNAL TAKES 24h 2m".
static bool showVoyager(long) {
  if (g_voyagerAu <= 0) return false;
  showHeader("VOYAGER1");
  char buf[32];
  snprintf(buf, sizeof(buf), "%.1fB MI", g_voyagerAu * MI_PER_AU / 1e9f);
  showFadeFrame(buf, 3000);
  int mins = (int)g_voyagerLightMin;
  snprintf(buf, sizeof(buf), "SIGNAL TAKES %dh %dm", mins / 60, mins % 60);
  showFadeFrame(buf, 1500);
  return true;
}

const Feed voyagerFeed = {"voyager", showVoyager, [] { return g_voyagerAu > 0; }, fetchVoyager, VOYAGER_REFETCH_MS};

#include "feeds/feed.h"

//  _____ _     _
// |_   _(_) __| | ___
//   | | | |/ _` |/ _ \
//   | | | | (_| |  __/
//   |_| |_|\__,_|\___|
//
// NOAA tide predictions for The Battery, NY (station 8518750) -- the nearest
// published tide station to home. time_zone=lst_ldt returns the station's own
// local time, already DST-adjusted, so no timezone math is needed beyond
// pulling hours/minutes back out of the string. 48 hours from the top of today
// comfortably covers "what's next" even late at night. (It has to be a real
// date: NOAA used to take begin_date=today, and now answers it with a 400.)
#define TIDE_URL_BASE    "https://api.tidesandcurrents.noaa.gov/api/prod/datagetter?range=48&station=" NOAA_STATION "&product=predictions&datum=MLLW&time_zone=lst_ldt&units=english&interval=hilo&format=json&begin_date="
#define TIDE_REFETCH_MS  14400000   // 4h -- plenty since every fetch already looks 48h ahead
#define TIDE_MAX_EVENTS  16

// wallSec is seconds-of-local-time in the same daysFromCivil() arithmetic
// space isoToEpoch() uses -- not a real UTC epoch, just an axis that's
// consistent with "now" converted the same way (see nowNyWallSec() below), so
// the two can be diffed directly for a countdown/lookup without ever
// materializing a real epoch for either side.
struct TideEvent {
  long  wallSec;
  float ft;
  char  type;   // 'H' or 'L'
};
static TideEvent g_tides[TIDE_MAX_EVENTS];
static int       g_tideCount = 0;

static void fetchTide() {
  time_t now = time(nullptr);
  if (now < CLOCK_VALID) return;  // no clock -> no date to ask for
  struct tm t;
  localtime_r(&now, &t);
  char today[16];
  strftime(today, sizeof(today), "%Y%m%d", &t);

  JsonDocument filter;
  filter["predictions"][0]["t"]    = true;
  filter["predictions"][0]["v"]    = true;
  filter["predictions"][0]["type"] = true;

  JsonDocument doc;
  if (!fetchJson({"TIDE", String(TIDE_URL_BASE) + today, 6000}, doc, &filter)) return;

  g_tideCount = 0;
  for (JsonObject p : doc["predictions"].as<JsonArray>()) {
    if (g_tideCount >= TIDE_MAX_EVENTS) break;
    int Y, Mo, D, h, m;
    if (sscanf(p["t"] | "", "%d-%d-%d %d:%d", &Y, &Mo, &D, &h, &m) < 5) continue;
    TideEvent &e  = g_tides[g_tideCount];
    e.wallSec     = daysFromCivil(Y, Mo, D) * 86400L + h * 3600L + m * 60L;
    e.ft          = atof(p["v"] | "0");
    const char *t = p["type"] | "H";
    e.type        = t[0];
    g_tideCount++;
  }
  Serial.printf("TIDE: %d predictions\n", g_tideCount);
}

static bool showTide(long nowEpoch) {
  if (g_tideCount == 0) return false;
  long nowWall = nowNyWallSec(nowEpoch);

  const TideEvent *next = nullptr;
  for (int i = 0; i < g_tideCount; i++) {
    if (g_tides[i].wallSec >= nowWall) { next = &g_tides[i]; break; }
  }
  if (!next) return false;  // ran off the 48h window; the next fetch refills it

  int h   = (int)((next->wallSec % 86400) / 3600);
  int m   = (int)((next->wallSec % 3600) / 60);
  int h12 = h % 12;
  if (h12 == 0) h12 = 12;

  scrollAcross("_-\x03 TIDE \x03-_");  // a wave: bottom, middle, top bar
  showFrame(next->type == 'H' ? "High" : "Low", 1300);
  char frame[20];
  snprintf(frame, sizeof(frame), "%d-%02d%s %.1fft", h12, m, h < 12 ? "am" : "pm", next->ft);
  showFadeFrame(frame, 2200);
  return true;
}

const Feed tideFeed = {"tide", showTide, [] { return g_tideCount > 0; }, fetchTide, TIDE_REFETCH_MS};

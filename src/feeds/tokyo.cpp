#include "feeds/feed.h"
#include "util/units.h"

//  _____     _
// |_   _|__ | | ___   _  ___
//   | |/ _ \| |/ / | | |/ _ \
//   | | (_) |   <| |_| | (_) |
//   |_|\___/|_|\_\\__, |\___/
//                 |___/
//
// Local time and weather in Kita City (EQ_REF_LAT/LON, same spot the quake
// distance is measured from), via Open-Meteo -- free, no key, ~400 bytes.
// The clock is our own NTP time shifted to JST; Japan has no DST.
#define TOKYO_WX_URL        "https://api.open-meteo.com/v1/forecast?latitude=" STR(EQ_REF_LAT) "&longitude=" STR(EQ_REF_LON) "&current=temperature_2m,weather_code"
#define TOKYO_WX_REFETCH_MS 1800000   // 30 min
#define TOKYO_UTC_OFFSET_S  32400     // JST = UTC+9

struct TokyoNow {
  float tempC = 0;
  int   code  = 0;   // WMO weather code
  bool  valid = false;
};
static TokyoNow g_tokyo;

// WMO weather interpretation code (what Open-Meteo returns) -> a few words.
static const char *wmoText(int c) {
  if (c == 0)  return "Clear";
  if (c == 1)  return "Mostly clear";
  if (c == 2)  return "Partly cloudy";
  if (c == 3)  return "Overcast";
  if (c <= 48) return "Fog";
  if (c <= 57) return "Drizzle";
  if (c <= 67) return "Rain";
  if (c <= 77) return "Snow";
  if (c <= 82) return "Showers";
  if (c <= 86) return "Snow showers";
  return "Thunderstorm";
}

static void fetchTokyo() {
  progBegin();
  String payload;
  if (!httpGet("TOKYO", TOKYO_WX_URL, payload)) {
    progEnd('X');
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload) || doc["current"]["temperature_2m"].isNull()) {
    Serial.println("TOKYO JSON parse error");
    progEnd('X');
    return;
  }
  g_tokyo.tempC = doc["current"]["temperature_2m"];
  g_tokyo.code  = doc["current"]["weather_code"] | 0;
  g_tokyo.valid = true;
  Serial.printf("TOKYO: %.1fC %s\n", g_tokyo.tempC, wmoText(g_tokyo.code));
  progEnd('*');
}

// Tokyo, the time there, the temperature in both units, then the sky.
static bool showTokyo(long nowEpoch) {
  if (!g_tokyo.valid) return false;
  showHeader("Tokyo");

  char frame[16];
  if (nowEpoch > CLOCK_VALID) {
    time_t t = (time_t)(nowEpoch + TOKYO_UTC_OFFSET_S);
    struct tm tmJst;
    gmtime_r(&t, &tmJst);
    int h12 = tmJst.tm_hour % 12;
    if (h12 == 0) h12 = 12;
    snprintf(frame, sizeof(frame), "%d-%02d%s", h12, tmJst.tm_min, tmJst.tm_hour < 12 ? "am" : "pm");
    showFrame(frame, 1500);
  }

  snprintf(frame, sizeof(frame), "%dC %dF", (int)roundf(g_tokyo.tempC), (int)roundf(cToF(g_tokyo.tempC)));
  showFrame(frame, 1500);
  showFadeFrame(wmoText(g_tokyo.code), 1500);
  return true;
}

const Feed tokyoFeed = {"tokyo", showTokyo, [] { return g_tokyo.valid; }, fetchTokyo, TOKYO_WX_REFETCH_MS};

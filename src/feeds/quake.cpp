#include "feeds/feed.h"

//                      _
//   __ _ _   _  __ _  | | _____
//  / _` | | | |/ _` | | |/ / _ \
// | (_| | |_| | (_| | |   <  __/
//  \__, |\__,_|\__,_| |_|\_\___|
//     |_|
//
// A notable earthquake near Tokyo. USGS gives the recent M4+ list; we surface
// one only if it's mag >= EQ_MIN_MAG or tsunami-flagged, and only if it landed
// in the last EQ_MAX_AGE_S seconds. Shown like a weather alert, except
// g_quakeTag shakes instead of blinking, then g_quakeLine scrolls steady
// (or "" when nothing).

// --- USGS earthquakes near Tokyo ---------------------------------------------
// The 5 most recent M>=4 within 300 km of Tokyo. We only *show* one if it's
// mag >= EQ_MIN_MAG or tsunami-flagged, AND it happened in the last EQ_MAX_AGE_S
// seconds -- needs an NTP clock for that window.
#define EQ_URL          "https://earthquake.usgs.gov/fdsnws/event/1/query?format=geojson&latitude=35.68&longitude=139.77&maxradiuskm=300&minmagnitude=4&orderby=time&limit=5"
#define EQ_REFETCH_MS   600000        // 10 min

static String g_quakeTag;   // "QUAKE" or "TSUNAMI"
static String g_quakeLine;  // "M5.2 74 KM NE"; "" when quiet

static void fetchQuake() {
  long now = (long)time(nullptr);
  if (now < CLOCK_VALID) return;      // no clock yet -> can't judge the 24h window

  JsonDocument doc;
  if (!fetchJson({"EQ", EQ_URL, 4000}, doc)) return;

  g_quakeLine = "";
  for (JsonObject f : doc["features"].as<JsonArray>()) {   // newest first
    JsonObject pr = f["properties"];
    float     mag = pr["mag"] | 0.0f;
    bool      tsu = (pr["tsunami"] | 0) != 0;
    long long tms = pr["time"] | 0LL;                       // epoch milliseconds
    long      age = now - (long)(tms / 1000);

    if (age < 0 || age > EQ_MAX_AGE_S) continue;            // too old / clock skew
    if (mag < settings.quakeMinMag && !tsu) continue;                 // not big enough, no tsunami

    JsonArray xy = f["geometry"]["coordinates"];             // [lon, lat, depth]
    float lon = xy[0] | 0.0f, lat = xy[1] | 0.0f;
    float km  = haversineKm(EQ_REF_LAT, EQ_REF_LON, lat, lon);
    g_quakeTag   = tsu ? "TSUNAMI" : "QUAKE";
    g_quakeLine  = "M" + String(mag, 1) + " " + String((int)roundf(km)) + " KM ";
    g_quakeLine += String(compass8(bearingDeg(EQ_REF_LAT, EQ_REF_LON, lat, lon)));
    break;
  }
  Serial.printf("EQ: %s\n", g_quakeLine.length() ? g_quakeLine.c_str() : "(none)");
}

// Like the weather alert, but the tag shakes instead of blinking.
static bool showQuake(long) {
  setBrightnessBoth(BRIGHT_FULL);
  shakeText(g_quakeTag);
  showFadeFrame(g_quakeLine, 2500);
  return true;
}

const Feed quakeFeed = {"quake", showQuake, [] { return g_quakeLine.length() > 0; }, fetchQuake, EQ_REFETCH_MS};

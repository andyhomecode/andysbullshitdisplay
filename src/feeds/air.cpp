#include "feeds/feed.h"

//     _    _
//    / \  (_)_ __
//   / _ \ | | '__|
//  / ___ \| | |
// /_/   \_\_|_|
//
// US AQI and UV index at home, via Open-Meteo's air-quality API -- free, no
// key, ~400 bytes. One fetch serves two feeds: Air (always) and UV
// (only once it's high), so fetchAir() gates itself rather than letting each
// one's own timer fetch it twice.
#define AIR_URL         "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" STR(HOME_LAT) "&longitude=" STR(HOME_LON) "&current=us_aqi,uv_index"
#define AIR_REFETCH_MS  1800000       // 30 min

struct AirNow {
  int   aqi = -1;  // -1 = no reading yet
  float uv  = -1;
};
static AirNow g_air;

static void fetchAir() {
  static RefetchTimer timer;
  if (!timer.due(AIR_REFETCH_MS)) return;

  progBegin();
  String payload;
  if (!httpGet("AIR", AIR_URL, payload)) {
    progEnd('X');
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload) || doc["current"]["us_aqi"].isNull()) {
    Serial.println("AIR JSON parse error");
    progEnd('X');
    return;
  }
  g_air.aqi = doc["current"]["us_aqi"];
  g_air.uv  = doc["current"]["uv_index"] | -1.0f;
  Serial.printf("AIR: AQI %d, UV %.1f\n", g_air.aqi, g_air.uv);
  progEnd('*');
}

static const char *aqiText(int aqi) {
  if (aqi <= 50)  return "Good";
  if (aqi <= 100) return "Moderate";
  if (aqi <= 150) return "Unhealthy for some";
  if (aqi <= 200) return "Unhealthy";
  if (aqi <= 300) return "Very unhealthy";
  return "Hazardous";
}

static const char *uvText(float uv) {
  if (uv < 3)  return "Low";
  if (uv < 6)  return "Moderate";
  if (uv < 8)  return "High";
  if (uv < 11) return "Very high";
  return "Extreme";
}

// Air, the AQI, then what it means. Blinks throughout once it's unhealthy.
static bool showAir(long) {
  if (g_air.aqi < 0) return false;
  bool bad = g_air.aqi >= AQI_BLINK;
  if (bad) blink(true);
  showNoiseFrame(center8("__AIR__"), 1300);  // scrambles in...
  noiseMorph(g_frame, "        ", -1);         // ...and back out
  g_frame = "        ";
  char frame[12];
  snprintf(frame, sizeof(frame), "AQI %d", g_air.aqi);
  showFrame(frame, 1500);
  showFadeFrame(aqiText(g_air.aqi), 1500);
  if (bad) blink(false);
  return true;
}

static bool showUv(long) {
  if (g_air.uv < UV_SHOW_MIN) return false;
  char frame[12];
  snprintf(frame, sizeof(frame), "UV %d", (int)roundf(g_air.uv));
  showFrame(frame, 1500);
  showFadeFrame(uvText(g_air.uv), 1500);
  return true;
}

const Feed airFeed = {"air", showAir, [] { return g_air.aqi >= 0; }, fetchAir, 0};
const Feed uvFeed = {"uv", showUv, [] { return g_air.uv >= UV_SHOW_MIN; }, fetchAir, 0};

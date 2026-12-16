#include "feeds/feed.h"
#include <HTTPClient.h>

//  _   _ _   _  ____
// | \ | | | | |/ ___|
// |  \| | |_| | |
// | |\  |  _  | |___
// |_| \_|_| |_|\____|
//
// The nearest active Atlantic named storm to home, if any. See the comment on
// NHC_URL below for the basin/depression filtering.

// --- NHC Atlantic tropical storms -------------------------------------------
// NHC's "what's active right now" feed. Unlike Citi Bike this is small --
// usually 0-1 storms worldwide, rarely more than a handful in-season -- so no
// streaming hack needed, just an ArduinoJson filter to drop the GIS/advisory
// sub-objects bundled into every storm entry that we don't use. Only Atlantic
// systems count (`id` starts "al" -- Pacific storms don't threaten NYC), and
// depressions are skipped (NHC hasn't named them yet). This is an ambient
// "something's out there" ping like the Tokyo quake, not a warning -- NWS and
// NYC OEM still own "it's about to hit you", once it's close enough for them
// to say so.
#define NHC_URL          "https://www.nhc.noaa.gov/CurrentStorms.json"
#define NHC_REFETCH_MS   1800000      // 30 min -- advisories update every few hours

struct HurricaneInfo {
  String name;
  String classification;  // "TS", "HU", "PTC", "EX", ...
  int    windKt = 0;
  float  distanceMi = -1;
  float  bearingFromHome = 0;   // which way it is from home
  float  moveDir = 0;           // which way it's heading
  int    moveSpeedMph = 0;
  bool   valid = false;
};
static HurricaneInfo g_hurricane;

// Saffir-Simpson category from max sustained wind (knots); 0 = not
// hurricane-strength.
static int hurricaneCategory(int windKt) {
  if (windKt >= 137) return 5;
  if (windKt >= 113) return 4;
  if (windKt >= 96)  return 3;
  if (windKt >= 83)  return 2;
  if (windKt >= 64)  return 1;
  return 0;
}

static void fetchHurricane() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(6000);
  http.begin(NHC_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("NHC HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  // Each storm entry also carries a pile of GIS/advisory sub-objects (track
  // cones, KMZ links, ...) we have no use for -- filter down to the handful
  // of scalar fields the display actually needs.
  JsonDocument filter;
  filter["activeStorms"][0]["id"]               = true;
  filter["activeStorms"][0]["name"]             = true;
  filter["activeStorms"][0]["classification"]   = true;
  filter["activeStorms"][0]["intensity"]        = true;
  filter["activeStorms"][0]["latitudeNumeric"]  = true;
  filter["activeStorms"][0]["longitudeNumeric"] = true;
  filter["activeStorms"][0]["movementDir"]      = true;
  filter["activeStorms"][0]["movementSpeed"]    = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.println("NHC JSON parse error");
    progEnd('X');
    return;
  }

  g_hurricane = HurricaneInfo();  // clear -- stays invalid unless one qualifies below
  float bestMi = -1;

  for (JsonObject s : doc["activeStorms"].as<JsonArray>()) {
    String id = String(s["id"] | "");
    if (!id.startsWith("al")) continue;                 // Atlantic basin only

    String cls = String(s["classification"] | "");
    if (cls == "TD" || cls == "STD") continue;          // not named yet -- TS and up all show

    float lat = s["latitudeNumeric"]  | 0.0f;
    float lon = s["longitudeNumeric"] | 0.0f;
    float mi  = haversineKm(HOME_LAT, HOME_LON, lat, lon) * 0.621371f;
    if (bestMi >= 0 && mi >= bestMi) continue;          // keep only the nearest

    bestMi = mi;
    g_hurricane.valid           = true;
    g_hurricane.name            = String(s["name"] | "");
    g_hurricane.classification  = cls;
    // NHC sends intensity as a JSON *string* ("50"), unlike the numeric
    // fields above -- ArduinoJson's `| default` only returns the real value
    // when is<T>() already matches the target type, so `s["intensity"] | 0`
    // would silently always be 0 here. as<int>() does the string->int
    // conversion `|` doesn't.
    g_hurricane.windKt          = s["intensity"].as<int>();
    g_hurricane.moveDir         = s["movementDir"]   | 0;
    g_hurricane.moveSpeedMph    = s["movementSpeed"] | 0;  // NHC reports this in mph already
    g_hurricane.distanceMi      = mi;
    g_hurricane.bearingFromHome = bearingDeg(HOME_LAT, HOME_LON, lat, lon);
  }

  Serial.printf("NHC: %s\n", g_hurricane.valid
      ? (g_hurricane.name + " " + String((int)g_hurricane.distanceMi) + "mi").c_str()
      : "(none)");
  progEnd(g_hurricane.valid ? '*' : '0');
}

// Five frames, same cadence as a bus arrival: a "NOAA NHC" header, name,
// strength, distance + direction from home, then heading -- the last one is
// what tells you whether it's actually coming this way or just passing
// through the ocean.
static bool showHurricane(long) {
  if (!g_hurricane.valid) return false;

  showHeader("NOAA NHC");
  showFrame(g_hurricane.name, 1300);  // natural case; truncated to 8 cols if it runs long

  char frame[16];
  int cat = hurricaneCategory(g_hurricane.windKt);
  if (cat > 0) {
    snprintf(frame, sizeof(frame), "CAT %d", cat);
  } else {
    int mph = (int)(g_hurricane.windKt * 1.15078f);
    snprintf(frame, sizeof(frame), "%s %dmph", g_hurricane.classification.c_str(), mph);
  }
  showFrame(frame, 1300);

  snprintf(frame, sizeof(frame), "%dmi %s", (int)g_hurricane.distanceMi,
           compass8(g_hurricane.bearingFromHome));
  showFrame(frame, 1300);

  snprintf(frame, sizeof(frame), "%s %dmph", compass8(g_hurricane.moveDir),
           g_hurricane.moveSpeedMph);
  showFrame(frame, 1300);
  return true;
}

const Feed hurricaneFeed = {"hurricane", showHurricane, [] { return g_hurricane.valid; }, fetchHurricane, NHC_REFETCH_MS};

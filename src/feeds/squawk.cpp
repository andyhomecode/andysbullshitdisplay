#include "feeds/feed.h"
#include "feeds/cap.h"

// --- Emergency squawks (see SQK_URL_BASE below) ----------------------------
// Shown with the urgent alerts, every cycle while it lasts.

// Emergency squawks anywhere near NYC: adsb.lol's per-squawk endpoint returns
// every aircraft worldwide currently squawking that code (usually none, so a
// ~100-byte answer). Checked most-serious first; the first code with a plane
// inside SQK_RADIUS_MI of home wins.
#define SQK_URL_BASE    "https://api.adsb.lol/v2/sqk/"
#define SQK_REFETCH_MS  120000        // 2 min

struct SquawkCode {
  const char *code;
  const char *meaning;
};
const SquawkCode SQUAWKS[] = {   // most serious first
  {"7500", "HIJACK"},
  {"7700", "EMERGENCY"},
  {"7600", "RADIO FAILURE"},
};

static String g_squawkTag;   // "SQK 7700"
static String g_squawkLine;  // "EMERGENCY UAL 123 B738 45 MI NE 12000 FT"; "" when clear

static void fetchSquawks() {
  String tag, line;
  for (const SquawkCode &sq : SQUAWKS) {
    progBegin();
    String payload;
    if (!httpGet("SQK", String(SQK_URL_BASE) + sq.code, payload)) {
      progEnd('X');
      continue;
    }

    JsonDocument filter;
    filter["ac"][0]["flight"]   = true;
    filter["ac"][0]["t"]        = true;
    filter["ac"][0]["lat"]      = true;
    filter["ac"][0]["lon"]      = true;
    filter["ac"][0]["alt_baro"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
      Serial.println("SQK JSON parse error");
      progEnd('X');
      continue;
    }

    float bestMi = SQK_RADIUS_MI;
    for (JsonObject a : doc["ac"].as<JsonArray>()) {
      if (a["lat"].isNull()) continue;
      float lat = a["lat"], lon = a["lon"];
      float mi  = haversineKm(HOME_LAT, HOME_LON, lat, lon) * 0.621371f;
      if (mi > bestMi) continue;
      bestMi = mi;

      String cs = String(a["flight"] | "");
      cs.trim();
      if (cs.length() > 3 && isAlpha(cs[0]) && isAlpha(cs[1]) && isAlpha(cs[2]))
        cs = cs.substring(0, 3) + " " + cs.substring(3);   // as in showPlane()
      long alt = a["alt_baro"] | 0L;                        // "ground" -> 0

      tag  = String("SQK ") + sq.code;
      line = String(sq.meaning) + " " + (cs.length() ? cs : String("UNKNOWN"));
      if (String(a["t"] | "").length()) line += " " + String(a["t"] | "");
      line += " " + String((int)roundf(mi)) + " MI " +
              compass8(bearingDeg(HOME_LAT, HOME_LON, lat, lon));
      if (alt > 0) line += " " + String(alt) + " FT";
    }
    progEnd(line.length() ? '*' : '0');
    if (line.length()) break;  // most serious code wins
  }
  g_squawkTag  = tag;
  g_squawkLine = line;
  Serial.printf("SQK: %s\n", line.length() ? line.c_str() : "(none)");
}

static bool showSquawk(long) {
  showAlert(g_squawkTag.c_str(), g_squawkLine);
  return true;
}

const Feed squawkFeed = {"squawk", showSquawk, [] { return g_squawkLine.length() > 0; }, fetchSquawks, SQK_REFETCH_MS};

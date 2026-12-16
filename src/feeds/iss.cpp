#include "feeds/feed.h"
#include <HTTPClient.h>

//  ___ ____ ____
// |_ _/ ___/ ___|
//  | |\___ \___ \
//  | | ___) |__) |
// |___|____/____/
//
// Straight-line distance from home to the ISS's current ground point. See the
// comment on ISS_URL below for why this isn't a real visible-pass predictor.

// --- ISS overhead ping -----------------------------------------------------
// wheretheiss.at is a free, no-key, single-satellite position API -- one
// small JSON object, no filter needed. Deliberately not a real visible-pass
// predictor (that needs sunlit-satellite/dark-observer math and an API like
// open-notify.org's iss-pass, which has a history of flaky uptime); this is
// just a "something's up there" ping like the plane tracker, straight-line
// distance from home to the ISS's ground point, so it can flash in broad
// daylight same as the middle of the night.
#define ISS_URL         "https://api.wheretheiss.at/v1/satellites/25544"
#define ISS_REFETCH_MS  20000         // it moves at ~7.7 km/s

static bool g_issOverhead = false;

static void fetchIss() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(ISS_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("ISS HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("ISS JSON parse error");
    progEnd('X');
    return;
  }

  float lat = doc["latitude"]  | 0.0f;
  float lon = doc["longitude"] | 0.0f;
  float km  = haversineKm(HOME_LAT, HOME_LON, lat, lon);
  g_issOverhead = km <= ISS_OVERHEAD_KM;
  Serial.printf("ISS: %.0f km away%s\n", km, g_issOverhead ? " -- OVERHEAD" : "");
  progEnd(g_issOverhead ? '*' : '0');
}

// One frame, same as a bus arrival -- shown only while it's actually overhead.
static bool showIss(long) {
  if (!g_issOverhead) return false;
  showHeader("ISS OVER");
  return true;
}

const Feed issFeed = {"iss", showIss, [] { return g_issOverhead; }, fetchIss, ISS_REFETCH_MS};

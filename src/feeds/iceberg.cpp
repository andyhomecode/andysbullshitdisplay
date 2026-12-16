#include "feeds/feed.h"
#include <HTTPClient.h>

//  _____ ___  _   _ _____ _____
// | ____/ _ \| \ | | ____|_   _|
// |  _|| | | |  \| |  _|   | |
// | |__| |_| | |\  | |___  | |
// |_____\___/|_| \_|_____| |_|
//
// NASA EONET (Earth Observatory Natural Event Tracker), free, no key -- used
// only for the biggest open Antarctic iceberg. Gotchas:
//  - `days=` (last-update window) doesn't trim an event's `geometry[]` track
//    history, so a tracked berg carries ~50 points. `magMin=` keeps only the
//    giants (~18 KB instead of ~94 KB for all of them), and the response is
//    still parsed straight off the stream through a filter rather than
//    buffered into a String. useHTTP10() keeps the server from
//    chunk-encoding the body, which ArduinoJson can't read off a raw stream.
//  - The National Ice Center updates berg sizes every few days, so one fetch
//    a day is plenty.
#define EONET_ICE_URL     "https://eonet.gsfc.nasa.gov/api/v3/events?" \
                          "category=seaLakeIce&status=open&days=30&magID=sq_NM&magMin=300"
#define EONET_REFETCH_MS  86400000    // 24h
#define MANHATTAN_SQMI    22.8f       // for iceberg scale

struct Iceberg {
  String name;          // "A81"
  float  sqnm = 0;      // area of the latest geometry point, NM^2
  bool   valid = false;
};
static Iceberg g_iceberg;

// Keeps the last data on an HTTP/parse error; clears it on an empty-but-OK
// response.
static void fetchIceberg() {
  progBegin();

  HTTPClient http;
  http.useHTTP10(true);  // no chunked body -- see above
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(8000);
  http.begin(EONET_ICE_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("EONET HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }

  JsonDocument filter;
  filter["events"][0]["title"]                         = true;
  filter["events"][0]["geometry"][0]["magnitudeValue"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream(),
                                             DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    Serial.printf("EONET JSON %s\n", err.c_str());
    progEnd('X');
    return;
  }

  g_iceberg = Iceberg();
  for (JsonObject e : doc["events"].as<JsonArray>()) {
    JsonArray geo = e["geometry"];
    if (geo.size() == 0) continue;
    float sqnm = geo[geo.size() - 1]["magnitudeValue"] | 0.0f;  // oldest-first
    if (g_iceberg.valid && sqnm <= g_iceberg.sqnm) continue;

    String name = e["title"] | "";
    if (name.startsWith("Iceberg ")) name = name.substring(8);
    g_iceberg.name  = name;
    g_iceberg.sqnm  = sqnm;
    g_iceberg.valid = true;
  }

  Serial.printf("EONET: %s\n", g_iceberg.valid ? g_iceberg.name.c_str() : "(none)");
  progEnd(g_iceberg.valid ? '*' : '0');
}

// Biggest open iceberg: name, area, and how many Manhattans that is.
static bool showIceberg(long) {
  if (!g_iceberg.valid) return false;

  char frame[20];
  showHeader("Iceberg");
  showFrame(g_iceberg.name, 1300);  // "A81"
  float sqmi = g_iceberg.sqnm * 1.32432f;
  snprintf(frame, sizeof(frame), "%d sqmi", (int)sqmi);
  showFrame(frame, 1300);
  int manhattans = (int)(sqmi / MANHATTAN_SQMI + 0.5f);
  if (manhattans >= 2) {
    snprintf(frame, sizeof(frame), "%dx Manhattan", manhattans);
    showFadeFrame(frame, 1500);
  }
  return true;
}

const Feed icebergFeed = {"iceberg", showIceberg, [] { return g_iceberg.valid; }, fetchIceberg, EONET_REFETCH_MS};

#include "feeds/feed.h"
#include <HTTPClient.h>
#include "feeds/cap.h"

//                    _   _
//  __      ____ __  | | | |
//  \ \ /\ / /\ \/ / | |_| |
//   \ V  V /  >  <  |  _  |
//    \_/\_/  /_/\_\ |_| |_|
//
// Basic NWS emergency info: if there's an active alert for our point, its event
// name gets a frame after the trains. Just the event -- no headline/instruction.
// NWS alerts are CAP messages (CAP-in-GeoJSON), so severity/urgency are kept
// alongside event via the shared CapAlert struct -- see capIsHighUrgency()
// in cap.cpp -- but unlike NYC OEM, NWS still shows *any* active alert for our
// point regardless of severity: the feed is already narrowly scoped to one
// point, so it doesn't need the same noise filter NYC OEM does.

// --- NWS weather alerts ----------------------------------------------------
// Active watches / warnings / advisories for our point. If the feed carries any
// feature, we show its "event" string (e.g. "Winter Weather Advisory") and
// nothing else. The alert list is at /alerts/active?point=, NOT /points/ (that
// one is just grid metadata and has no alerts).
#define WX_URL          "https://api.weather.gov/alerts/active?point=" STR(HOME_LAT) "," STR(HOME_LON)
#define WX_REFETCH_MS   300000        // 5 min -- alerts don't churn

static CapAlert g_wxAlert;  // e.g. event "Winter Weather Advisory"; event=="" when clear

static void fetchWeatherAlert() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);              // NWS asks for an identifying UA
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(WX_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("WX HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;  // keep the last known alert; don't drop a real one on a blip
  }
  String payload = http.getString();
  http.end();

  // Keep only features[*].properties.{event,severity,urgency} -- full alert
  // bodies are huge.
  JsonDocument filter;
  filter["features"][0]["properties"]["event"]    = true;
  filter["features"][0]["properties"]["severity"] = true;
  filter["features"][0]["properties"]["urgency"]  = true;
  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.println("WX JSON parse error");
    progEnd('X');
    return;
  }

  JsonArray feats = doc["features"];
  if (!feats.isNull() && feats.size() > 0) {
    JsonObject props = feats[0]["properties"];
    g_wxAlert.event    = String(props["event"]    | "");
    g_wxAlert.severity = String(props["severity"] | "");
    g_wxAlert.urgency  = String(props["urgency"]  | "");
  } else {
    g_wxAlert = CapAlert();
  }
  Serial.printf("WX: %s\n", g_wxAlert.event.length() ? g_wxAlert.event.c_str() : "(clear)");
  progEnd(g_wxAlert.event.length() ? '*' : '0');    // '0' == no active alert
}

// weather alert, source tag then just the title. Header is centered
// ("-=NWS=-") rather than left-justified like the other source tags.
static bool showNwsAlert(long) {
  showAlert(center8("-=NWS=-").c_str(), g_wxAlert.event);
  return true;
}

const Feed nwsAlertFeed = {"nws alert", showNwsAlert, [] { return g_wxAlert.event.length() > 0; }, fetchWeatherAlert, WX_REFETCH_MS};

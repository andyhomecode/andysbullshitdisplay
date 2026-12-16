#include "feeds/feed.h"
#include <HTTPClient.h>
#include "util/units.h"

//__        ____  __       _   _ _____        __
//\ \      / /\ \/ /  _ __ | \ | |  _ \\ \    / /
// \ \ /\ / /  \  /  | '_ \|  \| | | | \ \ /\ / /
//  \ V  V /   /  \  | | | | |\  | |_| |\ V  V /
//   \_/\_/   /_/\_\ |_| |_|_| \_|____/  \_/\_/
//
// Current conditions (KNYC / Central Park) and the first WXFC_PERIODS periods
// of the gridpoint forecast, cycling alongside the trains/buses like Citi
// Bike/ISS/hurricane -- no alert treatment, this is just weather.

// --- NWS current conditions + short forecast --------------------------------
// Two more api.weather.gov endpoints, same host as the alert feed, but
// each needs a one-time /points/{lat},{lon} lookup to resolve -- already done
// by hand for our point: KNYC (Central Park) is the nearest observation
// station, and OKX/34,42 is the forecast gridpoint -- so both live in config.h
// rather than being re-resolved on every boot.
#define WXNOW_URL        "https://api.weather.gov/stations/" NWS_STATION "/observations/latest"
#define WXNOW_REFETCH_MS 600000       // 10 min -- NWS observations update ~hourly
#define WXFC_URL         "https://api.weather.gov/gridpoints/" NWS_GRIDPOINT "/forecast"
#define WXFC_REFETCH_MS  1800000      // 30 min -- forecast text doesn't change that often

// WX conditions/forecast text scrolls rather than getting truncated (see
// showWxNow()/showWxForecast() below), so it's shown in full, in NWS's own
// mixed case -- abbreviating it used to shorten the scroll but made it read
// as cryptic fragments ("Chc T-storms/Sct Shwrs") rather than words.

struct WxNow {
  float  tempF     = 0;
  float  feelsF    = 0;
  bool   hasFeels  = false;  // only worth its own frame if it differs from tempF
  float  dewF      = 0;
  String conditions;
  bool   valid     = false;
};
static WxNow g_wxNow;

static void fetchWxNow() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  http.begin(WXNOW_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("WXNOW HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  JsonDocument filter;
  filter["properties"]["temperature"]["value"] = true;
  filter["properties"]["dewpoint"]["value"]    = true;
  filter["properties"]["heatIndex"]["value"]   = true;
  filter["properties"]["windChill"]["value"]   = true;
  filter["properties"]["textDescription"]      = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.println("WXNOW JSON parse error");
    progEnd('X');
    return;
  }

  JsonObject p = doc["properties"];
  if (p["temperature"]["value"].isNull()) {
    Serial.println("WXNOW: station has no current reading");
    progEnd('0');  // keep the last known reading
    return;
  }

  float tempC  = p["temperature"]["value"] | 0.0f;
  float dewC   = p["dewpoint"]["value"]    | tempC;
  float feelsC = tempC;
  if (!p["heatIndex"]["value"].isNull())      feelsC = p["heatIndex"]["value"];
  else if (!p["windChill"]["value"].isNull()) feelsC = p["windChill"]["value"];

  g_wxNow.tempF      = cToF(tempC);
  g_wxNow.dewF       = cToF(dewC);
  g_wxNow.feelsF     = cToF(feelsC);
  g_wxNow.hasFeels   = fabsf(g_wxNow.feelsF - g_wxNow.tempF) >= 3.0f;
  g_wxNow.conditions = String(p["textDescription"] | "");
  g_wxNow.valid      = true;

  Serial.printf("WXNOW: %.0fF feels %.0fF dew %.0fF %s\n",
      g_wxNow.tempF, g_wxNow.feelsF, g_wxNow.dewF, g_wxNow.conditions.c_str());
  progEnd('*');
}

// Header, temp, feels-like (only when it actually differs), dew point, then
// the conditions text, in NWS's own natural mixed case. Conditions text is
// free-form/variable-length (unlike the tag+number frames above it), so it
// gets the fade/slide/marquee treatment like the quake line or plane details
// rather than getting silently truncated at 8 columns.
static bool showWxNow(long) {
  if (!g_wxNow.valid) return false;

  showHeader("Weather");

  char frame[16];
  snprintf(frame, sizeof(frame), "Temp %dF", (int)roundf(g_wxNow.tempF));
  showFrame(frame, 1300);

  if (g_wxNow.hasFeels) {
    snprintf(frame, sizeof(frame), "Feel %dF", (int)roundf(g_wxNow.feelsF));
    showFrame(frame, 1300);
  }

  snprintf(frame, sizeof(frame), "Dew %dF", (int)roundf(g_wxNow.dewF));
  showFrame(frame, 1300);

  if (g_wxNow.conditions.length()) {
    showFadeFrame(g_wxNow.conditions, 2000);
  }
  return true;
}

struct WxForecastPeriod {
  String name;           // NWS's own period name, e.g. "Tonight" -- these are
                          // relative to now, not fixed daily slots, so we show
                          // it as-is (aside from case) rather than guessing
                          // "today/tonight/tomorrow"
  String shortForecast;
};
static WxForecastPeriod g_wxForecast[WXFC_PERIODS];
static bool             g_haveWxForecast = false;

static void fetchWxForecast() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(6000);
  http.begin(WXFC_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("WXFC HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  JsonDocument filter;
  filter["properties"]["periods"][0]["name"]          = true;
  filter["properties"]["periods"][0]["shortForecast"] = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.println("WXFC JSON parse error");
    progEnd('X');
    return;
  }

  int n = 0;
  for (JsonObject p : doc["properties"]["periods"].as<JsonArray>()) {
    if (n >= WXFC_PERIODS) break;
    g_wxForecast[n].name          = String(p["name"] | "");
    g_wxForecast[n].shortForecast = String(p["shortForecast"] | "");
    n++;
  }
  g_haveWxForecast = (n > 0);
  Serial.printf("WXFC: %d periods\n", n);
  progEnd(n > 0 ? '*' : '0');
}

// Two frames per period: its name (e.g. "Tonight", "This Afternoon") as a
// header-style label, then its shortForecast as content -- both can run well
// past 8 columns (period names like "This Afternoon" or "Sunday Night"
// included), so neither gets silently truncated; the label just snaps in
// like other header tags, the forecast text gets the fade/slide/marquee
// treatment like the conditions text above.
static bool showWxForecast(long) {
  if (!g_haveWxForecast) return false;
  scrollAcross("...AND NOW FOR YOUR LOCAL FORECAST");
  for (int i = 0; i < WXFC_PERIODS; i++) {
    if (!g_wxForecast[i].name.length()) continue;
    showText(g_wxForecast[i].name, -1, 1800);
    showFadeFrame(g_wxForecast[i].shortForecast, 2000);
  }
  return true;
}

const Feed wxNowFeed = {"wx now", showWxNow, [] { return g_wxNow.valid; }, fetchWxNow, WXNOW_REFETCH_MS};
const Feed forecastFeed = {"forecast", showWxForecast, [] { return g_haveWxForecast; }, fetchWxForecast, WXFC_REFETCH_MS};

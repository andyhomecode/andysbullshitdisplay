#include "feeds/feed.h"
#include <HTTPClient.h>

//  _   _       _ _     _
// | | | | ___ | (_) __| | __ _ _   _
// | |_| |/ _ \| | |/ _` |/ _` | | | |
// |  _  | (_) | | | (_| | (_| | |_| |
// |_| |_|\___/|_|_|\__,_|\__,_|\__, |
//                              |___/
//
// Next US public holiday, via Nager.Date's free no-key API. The list comes
// back soonest-first; we keep the first entry that's actually observed here
// -- `global:true` (nationwide) or `counties` includes "US-NY" -- since a
// state-specific one elsewhere in the list (e.g. some states' Columbus Day
// vs. others' Indigenous Peoples' Day, same date) isn't necessarily the one
// that applies at home. Japan's next holiday comes from the same API.
#define HOLIDAY_URL         "https://date.nager.at/api/v3/NextPublicHolidays/US"
#define JP_HOLIDAY_URL      "https://date.nager.at/api/v3/NextPublicHolidays/JP"
#define HOLIDAY_REFETCH_MS  43200000   // 12h -- the list only changes once a holiday passes

struct Holiday {
  String name;
  long   civilDay = 0;   // daysFromCivil() of the holiday's date
  bool   valid    = false;
};
static Holiday g_holiday;
static Holiday g_jpHoliday;

// Fills `out` with the first holiday in `url`'s list that's nationwide or,
// when `county` is given, observed there.
static void fetchHolidayFrom(const char *tag, const char *url, const char *county, Holiday &out) {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  http.begin(url);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("%s HTTP %d\n", tag, code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  JsonDocument filter;
  filter[0]["date"]     = true;
  filter[0]["name"]     = true;
  filter[0]["global"]   = true;
  filter[0]["counties"] = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.printf("%s JSON parse error\n", tag);
    progEnd('X');
    return;
  }

  out.valid = false;
  for (JsonObject h : doc.as<JsonArray>()) {
    bool appliesHere = h["global"] | false;
    if (!appliesHere && county) {
      for (JsonVariant c : h["counties"].as<JsonArray>()) {
        if (strcmp(c.as<const char *>(), county) == 0) { appliesHere = true; break; }
      }
    }
    if (!appliesHere) continue;

    int Y, Mo, D;
    if (sscanf(h["date"] | "", "%d-%d-%d", &Y, &Mo, &D) < 3) continue;
    out.name     = String(h["name"] | "");
    out.civilDay = daysFromCivil(Y, Mo, D);
    out.valid    = true;
    break;  // list is soonest-first
  }
  Serial.printf("%s: %s\n", tag, out.valid ? out.name.c_str() : "(none applicable)");
  progEnd(out.valid ? '*' : '0');
}

static void fetchHoliday()   { fetchHolidayFrom("HOLIDAY", HOLIDAY_URL, "US-NY", g_holiday); }
static void fetchJpHoliday() { fetchHolidayFrom("JP HOLIDAY", JP_HOLIDAY_URL, nullptr, g_jpHoliday); }
static bool showHolidayFrom(const Holiday &h, const char *header, long nowEpoch);
static bool showHoliday(long nowEpoch)   { return showHolidayFrom(g_holiday, "Holiday", nowEpoch); }
static bool showJpHoliday(long nowEpoch) { return showHolidayFrom(g_jpHoliday, "Japan", nowEpoch); }

// Header, the holiday's name, then a countdown in days.
static bool showHolidayFrom(const Holiday &h, const char *header, long nowEpoch) {
  if (!h.valid) return false;

  time_t t = (time_t)nowEpoch;
  struct tm tmLocal;
  localtime_r(&t, &tmLocal);
  long today = daysFromCivil(tmLocal.tm_year + 1900, tmLocal.tm_mon + 1, tmLocal.tm_mday);
  long daysAway = h.civilDay - today;
  if (daysAway < 0) daysAway = 0;  // stale cache from just after it passed; next fetch refills

  showHeader(header);
  showFadeFrame(h.name, 2000);
  char frame[10];
  snprintf(frame, sizeof(frame), "%ldd", daysAway);
  showFrame(frame, 1300);
  return true;
}

const Feed holidayFeed = {"holiday", showHoliday, [] { return g_holiday.valid; }, fetchHoliday, HOLIDAY_REFETCH_MS};
const Feed jpHolidayFeed = {"jp holiday", showJpHoliday, [] { return g_jpHoliday.valid; }, fetchJpHoliday, HOLIDAY_REFETCH_MS};

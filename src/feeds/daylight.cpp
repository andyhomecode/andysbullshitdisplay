#include "feeds/feed.h"

//  ____              _ _       _     _
// |  _ \  __ _ _   _| (_) __ _| |__ | |_
// | | | |/ _` | | | | | |/ _` | '_ \| __|
// | |_| | (_| | |_| | | | (_| | | | | |_
// |____/ \__,_|\__, |_|_|\__, |_| |_|\__|
//              |___/     |___/
//
// How much daylight today, and how that compares with yesterday -- two calls
// to the same sunrise-sunset.org API as the sunrise/sunset feed, which takes
// date=today / date=yesterday directly and returns day_length in seconds.
#define DAYLEN_URL_BASE   "https://api.sunrise-sunset.org/json?lat=" STR(HOME_LAT) "&lng=" STR(HOME_LON) "&formatted=0&tzid=America/New_York&date="
#define DAYLEN_REFETCH_MS 21600000    // 6h

static long g_dayLen[2] = {-1, -1};  // seconds: [0] today, [1] yesterday

static void fetchDaylight() {
  const char *days[2] = {"today", "yesterday"};
  for (int i = 0; i < 2; i++) {
    progBegin();
    String payload;
    if (!httpGet("DAYLEN", String(DAYLEN_URL_BASE) + days[i], payload)) {
      progEnd('X');
      continue;
    }
    JsonDocument filter;
    filter["results"]["day_length"] = true;
    JsonDocument doc;
    if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
      Serial.println("DAYLEN JSON parse error");
      progEnd('X');
      continue;
    }
    long len = doc["results"]["day_length"] | -1L;
    if (len > 0) g_dayLen[i] = len;
    progEnd(len > 0 ? '*' : '0');
  }
  Serial.printf("DAYLEN: %ld s, yesterday %ld s\n", g_dayLen[0], g_dayLen[1]);
}

// Daylight, today's length, then the change since yesterday ("-2m40s").
static bool showDaylight(long) {
  if (g_dayLen[0] < 0 || g_dayLen[1] < 0) return false;
  char frame[16];
  showHeader("Daylight");
  snprintf(frame, sizeof(frame), "%ldh%02ldm", g_dayLen[0] / 3600, (g_dayLen[0] % 3600) / 60);
  showFrame(frame, 1500);
  long d    = g_dayLen[0] - g_dayLen[1];
  char sign = d < 0 ? '-' : '+';
  d = labs(d);
  if (d >= 60) snprintf(frame, sizeof(frame), "%c%ldm%02lds", sign, d / 60, d % 60);
  else         snprintf(frame, sizeof(frame), "%c%lds", sign, d);
  showFrame(frame, 1500);
  return true;
}

const Feed daylightFeed = {"daylight", showDaylight, [] { return g_dayLen[0] > 0 && g_dayLen[1] > 0; }, fetchDaylight, DAYLEN_REFETCH_MS};

#include "feeds/feed.h"

// __        __   _ _
// \ \      / /__| | |
//  \ \ /\ / / _ \ | |
//   \ V  V /  __/ | |
//    \_/\_/ \___|_|_|
//
// Groundwater in USGS's monitoring well at SUNY New Paltz (U-1620), in feet
// below the land surface, against the history for today's date: the mean,
// shallowest and deepest daily means, 2004 on. Free, no key, 50 requests an
// hour. A reading is taken every 15 min and posted about hourly. The statistics
// API is in beta. (The older waterservices.usgs.gov shuts down Feb 2027.)

#define WELL_NOW_URL    "https://api.waterdata.usgs.gov/ogcapi/v1/collections/latest-continuous/items?f=json&parameter_code=72019&properties=time,value&skipGeometry=true&monitoring_location_id=" WELL_SITE
#define WELL_STATS_URL  "https://api.waterdata.usgs.gov/statistics/v0/observationNormals?parameter_code=72019&computation_type=arithmetic_mean&computation_type=minimum&computation_type=maximum&monitoring_location_id=" WELL_SITE
#define WELL_REFETCH_MS 1800000        // 30 min
#define WELL_MAX_AGE_S  (24L * 3600)   // ignore a reading older than this

struct Well {
  float depth = -1;         // ft below the surface; -1 = no reading
  long  readAt = 0;         // UTC epoch
  int   statsDay = 0;       // month * 100 + day the three below are for; 0 = none
  float mean = 0, shallowest = 0, deepest = 0;
};
static Well g_well;

static void fetchWellStats(int month, int day) {
  g_well.statsDay = 0;
  char range[48];
  snprintf(range, sizeof(range), "&start_date=%02d-%02d&end_date=%02d-%02d", month, day, month, day);
  progBegin();
  String payload;
  JsonDocument doc;
  if (!httpGet("WELL STATS", WELL_STATS_URL + String(range), payload) || deserializeJson(doc, payload)) {
    progEnd('X');
    return;
  }
  float mean = 0, lo = 0, hi = 0;
  for (JsonObjectConst v : doc["features"][0]["properties"]["data"][0]["values"].as<JsonArrayConst>()) {
    String kind = v["computation"] | "";
    float  ft   = atof(v["value"] | "0");  // a string: "25.19"
    if (kind == "arithmetic_mean") mean = ft;
    if (kind == "minimum") lo = ft;
    if (kind == "maximum") hi = ft;
  }
  if (mean > 0 && lo > 0 && hi > 0) {
    g_well.mean       = mean;
    g_well.shallowest = min(lo, hi);  // USGS calls the highest water, not the biggest depth, "maximum"
    g_well.deepest    = max(lo, hi);
    g_well.statsDay   = month * 100 + day;
  }
  Serial.printf("WELL STATS: mean %.2f, %.2f to %.2f\n", mean, g_well.shallowest, g_well.deepest);
  progEnd(g_well.statsDay ? '*' : '0');
}

static void fetchWell() {
  progBegin();
  String payload;
  JsonDocument doc;
  if (!httpGet("WELL", WELL_NOW_URL, payload) || deserializeJson(doc, payload)) {
    progEnd('X');
    return;
  }
  JsonObjectConst r = doc["features"][0]["properties"];
  const char *v = r["value"] | "";  // a string: "22.43"
  if (v[0]) {                       // a missing reading keeps the last one
    g_well.depth  = atof(v);
    g_well.readAt = isoToEpoch(r["time"] | "");
  }
  Serial.printf("WELL: %s\n", v[0] ? v : "(none)");
  progEnd(v[0] ? '*' : '0');

  time_t now = time(nullptr);
  if (now < CLOCK_VALID) return;  // no clock -> no date to compare with
  struct tm t;
  localtime_r(&now, &t);
  if (g_well.statsDay != (t.tm_mon + 1) * 100 + t.tm_mday) fetchWellStats(t.tm_mon + 1, t.tm_mday);
}

static bool hasWell() {
  return g_well.depth > 0 && (long)time(nullptr) - g_well.readAt < WELL_MAX_AGE_S;
}

// N.P. WELL, the water level, then how far it is from the mean for the date,
// with the mean drawn as a line at each end: under the number when the water's
// over it, above when it's under. RECORD HIGH wipes up, RECORD LOW down. The
// name comes round again at the end.
static bool showWell(long) {
  if (!hasWell()) return false;
  const Well &w = g_well;
  String name = center8(foldDots(WELL_NAME));
  showHeader(name);

  char buf[16];
  snprintf(buf, sizeof(buf), " -%05.2f", w.depth);  // the space lines the digits up with the next frame
  showFrame(buf, 4000);

  if (w.statsDay) {
    float over = w.mean - w.depth;  // + = more water than usual
    char  line = over >= 0 ? '_' : GLYPH_TOP_CH;
    snprintf(buf, sizeof(buf), "%c%+06.2f%c", line, over, line);
    showFrame(buf, 5000);

    bool high = w.depth < w.shallowest, low = w.depth > w.deepest;
    if (high || low) {
      for (const char *word : {"RECORD", high ? "HIGH" : "LOW"}) {
        String next = center8(word);
        wipeVertical(g_frame, next, high);
        g_frame = next;
        delay(1200);
      }
    }
  }
  showFrame(name, 1500);
  return true;
}

const Feed wellFeed = {"well", showWell, hasWell, fetchWell, WELL_REFETCH_MS};

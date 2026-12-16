#include "feeds/feed.h"
#include <HTTPClient.h>

//  _               _
// | |__  _   _ ___| |_ ___
// | '_ \| | | / __| __/ _ \
// | |_) | |_| \__ \ ||  __/
// |_.__/ \__,_|___/\__\___|
//
// by the way, Claude is terrible at doing figlets.
// "buste"?  
// 
// Upcoming buses at each stop in BUS_FEEDS (M14A -> Abingdon Sq, M9 -> Battery
// Pk City). Each stop is one-directional so no direction filtering, but stops
// carry more than one route, so keep only the feed's linePrefix.

// --- MTA BusTime (SIRI stop-monitoring) ----------------------------------
// Upcoming buses at one or more stops. Needs BUSTIME_API_KEY from
// include/secrets.h (free key: https://register.developer.obanyc.com/).
// Empty key -> the whole bus section is skipped.
#define BUS_URL_BASE    "https://bustime.mta.info/api/siri/stop-monitoring-v2.json"
#define BUS_REFETCH_MS  30000

#define NUM_BUS_FEEDS (sizeof(BUS_FEEDS) / sizeof(BUS_FEEDS[0]))

struct BusArrival {
  long epoch;
};

static BusArrival g_bus[NUM_BUS_FEEDS][BUS_MAX];
static int        g_busCount[NUM_BUS_FEEDS] = {0};

// Fetch one stop and refill g_bus[fi] / g_busCount[fi]. On any HTTP/JSON
// trouble it leaves the previous list in place.
static void fetchOneBusFeed(int fi) {
  const BusFeed &feed = BUS_FEEDS[fi];

  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(String(BUS_URL_BASE) + "?key=" + BUSTIME_API_KEY +
             "&MonitoringRef=" + feed.stopRef);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("BUS %s HTTP %d\n", feed.linePrefix, code);
    http.end();
    progEnd('X');
    return;
  }
  String payload = http.getString();
  http.end();

  // One stop's SIRI response is small (a few KB), so just parse the whole
  // thing -- no filter. (An earlier filter build was silently empty, which is
  // why no buses ever showed.) SIRI nests fairly deep, so lift the limit.
  JsonDocument doc;
  DeserializationError err =
      deserializeJson(doc, payload, DeserializationOption::NestingLimit(20));
  if (err) {
    Serial.printf("BUS %s parse error: %s\n", feed.linePrefix, err.c_str());
    progEnd('X');
    return;
  }

  JsonArray visits = doc["Siri"]["ServiceDelivery"]["StopMonitoringDelivery"][0]
                        ["MonitoredStopVisit"];
  int n = 0;
  for (JsonObject v : visits) {
    if (n >= BUS_MAX) break;
    JsonObject j = v["MonitoredVehicleJourney"];

    // PublishedLineName is an array in SIRI v2 (["M14A-SBS"]); tolerate a
    // bare string too.
    JsonVariant ln = j["PublishedLineName"];
    String line = ln.is<JsonArray>() ? String(ln[0] | "") : String(ln | "");
    if (!line.startsWith(feed.linePrefix)) continue;

    JsonObject mc = j["MonitoredCall"];
    long e = isoToEpoch(mc["ExpectedArrivalTime"] | "");
    if (e == 0) e = isoToEpoch(mc["AimedArrivalTime"] | "");
    if (e == 0) continue;

    g_bus[fi][n].epoch = e;
    n++;
  }
  g_busCount[fi] = n;
  Serial.printf("BUS %s: %d\n", feed.linePrefix, n);
  progEnd(n > 0 ? '*' : '0');
}

static void fetchBuses() {
  if (BUSTIME_API_KEY[0] == '\0') return;  // no key compiled in -> section off
  for (size_t fi = 0; fi < NUM_BUS_FEEDS; fi++) fetchOneBusFeed(fi);
}

static bool hasBuses() {
  for (size_t i = 0; i < NUM_BUS_FEEDS; i++) if (g_busCount[i]) return true;
  return false;
}

// A bus rolls through -- roof over a front wheel, BUS, roof over dual back
// wheels -- then for each stop with buses, run through the
// upcoming arrivals, each one its own frame carrying the route tag and the
// countdown: "M14 12mn" / "M9 12min" / "M14 NOW". "min" is trimmed to "mn" when
// the whole thing would overflow the 8 columns (M14 + two-digit minutes). SIRI
// hands them back soonest-first already.
static bool showBuses(long nowEpoch) {
  if (!hasBuses()) return false;
  scrollAcross("  [\x03\x04\x03 BUS \x04\x03\x04\x03]");
  for (size_t fi = 0; fi < NUM_BUS_FEEDS; fi++) {
    if (g_busCount[fi] == 0) continue;

    const char *disp = BUS_FEEDS[fi].disp;
    for (int i = 0; i < g_busCount[fi]; i++) {
      long mins = (g_bus[fi][i].epoch - nowEpoch + 30) / 60;

      char frame[16];
      if (mins <= 0) {
        snprintf(frame, sizeof(frame), "%s NOW", disp);
      } else {
        if (mins > 99) mins = 99;
        snprintf(frame, sizeof(frame), "%s %ldmin", disp, mins);
        if (strlen(frame) > 8)  // "M14 12min" -> "M14 12mn"
          snprintf(frame, sizeof(frame), "%s %ldmn", disp, mins);
      }
      showFrame(frame, 1300);
    }
  }
  return true;
}

const Feed busesFeed = {"buses", showBuses, hasBuses, fetchBuses, BUS_REFETCH_MS};

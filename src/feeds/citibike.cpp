#include "feeds/feed.h"
#include <HTTPClient.h>

//   ____ _ _   _  ____  _ _
//  / ___(_) |_(_) __ )(_) | _____
// | |   | | __| |  _ \| | |/ / _ \
// | |___| | |_| | |_) | |   <  __/
//  \____|_|\__|_|____/|_|_|\_\___|
//
// Bikes + docks available at the Clinton St & Grand St corner, summed across
// its two station_ids (see CITIBIKE_STATION_IDS in config.h). -1 means "no reading
// yet" so showCitibike() can stay quiet on first boot instead of flashing 0s.

// GBFS has no per-station query -- station_status.json is a single dump of
// all ~2500 NYC stations (~1 MB). That's far too big to buffer into a String
// or ArduinoJson doc on an ESP32-S3 without PSRAM, so fetchCitibike() streams
// the HTTP response and hand-scans for our two station_id strings instead of
// parsing JSON at all (same reasoning as xmlTag(): flat text search
// instead of pulling in more parsing machinery than the job needs).
#define CITIBIKE_STATUS_URL "https://gbfs.citibikenyc.com/gbfs/en/station_status.json"
#define CITIBIKE_REFETCH_MS 30000

#define NUM_CITIBIKE_STATIONS (sizeof(CITIBIKE_STATION_IDS) / sizeof(CITIBIKE_STATION_IDS[0]))

static long g_citibikeBikes = -1;
static long g_citibikeDocks = -1;

// Finds "key"<:><spaces><digits> in `window` and returns the digits, or -1 if
// `key` isn't there. Tolerant of the feed being minified or not -- it's a
// public GBFS mirror, not a contract.
static long jsonIntAfterKey(const String &window, const char *key) {
  int i = window.indexOf(String("\"") + key + "\"");
  if (i < 0) return -1;
  int colon = window.indexOf(':', i);
  if (colon < 0) return -1;
  int j = colon + 1;
  while (j < (int)window.length() && window[j] == ' ') j++;
  int start = j;
  while (j < (int)window.length() && isDigit(window[j])) j++;
  return (j == start) ? -1 : window.substring(start, j).toInt();
}

static void fetchCitibike() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(8000);
  http.begin(CITIBIKE_STATUS_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("CITIBIKE HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;
  }

  // Stream the body and hand-scan for our station_ids, rather than buffering
  // the ~1 MB all-stations payload -- see the comment on CITIBIKE_STATUS_URL.
  WiFiClient *stream = http.getStreamPtr();
  bool found[NUM_CITIBIKE_STATIONS] = {false};
  long bikes[NUM_CITIBIKE_STATIONS] = {0};
  long docks[NUM_CITIBIKE_STATIONS] = {0};
  size_t stillLooking = NUM_CITIBIKE_STATIONS;

  String buf;
  buf.reserve(1600);
  char chunk[257];
  unsigned long start = millis();
  while (http.connected() && stillLooking > 0 && millis() - start < 10000) {
    size_t avail = stream->available();
    if (avail == 0) { delay(1); continue; }
    if (avail > sizeof(chunk) - 1) avail = sizeof(chunk) - 1;
    size_t got = stream->readBytes(chunk, avail);
    chunk[got] = '\0';
    buf += chunk;
    if (buf.length() > 1400) buf.remove(0, buf.length() - 1400);  // keep a tail window

    for (size_t i = 0; i < NUM_CITIBIKE_STATIONS; i++) {
      if (found[i]) continue;
      int p = buf.indexOf(CITIBIKE_STATION_IDS[i]);
      if (p < 0) continue;
      int windowEnd = p + 400;
      if (windowEnd > (int)buf.length()) windowEnd = buf.length();
      String window = buf.substring(p, windowEnd);
      long ba = jsonIntAfterKey(window, "num_bikes_available");
      long da = jsonIntAfterKey(window, "num_docks_available");
      if (ba < 0 || da < 0) continue;  // fields not fully buffered yet -- retry next chunk
      bikes[i] = ba;
      docks[i] = da;
      found[i] = true;
      stillLooking--;
    }
  }
  http.end();

  if (stillLooking > 0) {
    Serial.printf("CITIBIKE: only found %d/%d stations\n",
                  (int)(NUM_CITIBIKE_STATIONS - stillLooking), (int)NUM_CITIBIKE_STATIONS);
    progEnd('X');
    return;  // keep the last known reading rather than show a partial total
  }

  g_citibikeBikes = 0;
  g_citibikeDocks = 0;
  for (size_t i = 0; i < NUM_CITIBIKE_STATIONS; i++) {
    g_citibikeBikes += bikes[i];
    g_citibikeDocks += docks[i];
  }
  Serial.printf("CITIBIKE: %ld bikes, %ld docks\n", g_citibikeBikes, g_citibikeDocks);
  progEnd('*');
}

// A bike rides in ahead of the name, which parks and gets an arrow through it.
static void showCitibikeHeader() {
  scrollIn("   " BIKE "    CitiBike", 160);
  delay(300);
  arrowHighlight("CitiBike", true, 80);
  delay(1000);
}

// Header, then two frames, same cadence as a bus arrival: bike count then
// dock count.
static bool showCitibike(long) {
  if (g_citibikeBikes < 0) return false;  // no reading yet
  showCitibikeHeader();
  char frame[16];
  snprintf(frame, sizeof(frame), "%ld bikes", g_citibikeBikes);
  showFrame(frame, 1300);
  snprintf(frame, sizeof(frame), "%ld docks", g_citibikeDocks);
  showFrame(frame, 1300);
  return true;
}

const Feed citibikeFeed = {"citibike", showCitibike, [] { return g_citibikeBikes >= 0; }, fetchCitibike, CITIBIKE_REFETCH_MS};

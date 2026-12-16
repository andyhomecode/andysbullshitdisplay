#include "feeds/feed.h"
#include <HTTPClient.h>

//  _____             _
// |_   _| __ __ _ ___(_)_ __  ___
//   | || '__/ _` |_  / | '_ \/ __|
//   | || | | (_| |/ /| | | | \__ \
//   |_||_|  \__,_/___|_|_| |_|___/
//
// Countdown to the next F trains at East Broadway, both directions.

#define API_URL_BASE   "https://api.wheresthefuckingtrain.com/by-id/"
#define REFETCH_MS     30000  // re-hit the server about this often; the display loops faster

// One cached F arrival: absolute epoch + which way it's headed ('U' uptown /
// 'D' downtown). Both directions get merged into one soonest-first list.
struct TrainArrival {
  long epoch;
  char dir;
};

// Up to NUM_TRAINS each way, merged and sorted soonest-first for display.
static TrainArrival g_trains[2 * NUM_TRAINS];
static int          g_trainCount     = 0;
static long         g_trainFetchEpoch  = 0;   // "now" at the moment of the last successful fetch
static unsigned long g_lastTrainFetchMs = 0;
static bool         g_haveTrainData  = false;

// Hit the JSON proxy and refill g_trains/g_trainCount. Unlike the other
// feeds' RefetchTimer-gated fetches, this keeps retrying every time the
// trains get picked (not just every REFETCH_MS) until the first parse
// succeeds, since a stale/empty countdown is worse than an extra request.
static void fetchTrains() {
  if (g_haveTrainData && millis() - g_lastTrainFetchMs < REFETCH_MS) return;

  progBegin();
  // Make HTTP GET to the MTA JSON proxy
  HTTPClient http;
  http.begin(String(API_URL_BASE) + STOP_ID);
  int httpCode = http.GET();
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    Serial.println(payload);

    // Parse JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);
    if (error) {
      Serial.print("JSON parse error: ");
      Serial.println(error.c_str());
      progEnd('X');
      blink(true);
    } else {
      blink(false);

      // "now" from NTP, or fall back to the feed's own update time
      long nowEpoch = (long)time(nullptr);
      if (nowEpoch < CLOCK_VALID) {
        nowEpoch = isoToEpoch(doc["updated"] | "");
      }

      // N == northbound (uptown), S == southbound (downtown / Brooklyn).
      // Take up to NUM_TRAINS from each, tagged with direction; the feed
      // occasionally lists a stray non-F route here, so keep F only.
      g_trainCount = 0;
      struct { const char *key; char dir; } dirs[] = {{"N", 'U'}, {"S", 'D'}};
      for (auto &d : dirs) {
        int added = 0;
        for (JsonObject t : doc["data"][0][d.key].as<JsonArray>()) {
          if (added >= NUM_TRAINS) break;
          if (String(t["route"] | "") != "F") continue;
          long e = isoToEpoch(t["time"] | "");
          if (e > 0) {
            g_trains[g_trainCount].epoch = e;
            g_trains[g_trainCount].dir   = d.dir;
            g_trainCount++;
            added++;
          }
        }
      }

      // Sort soonest-first (tiny list, plain insertion sort).
      for (int a = 1; a < g_trainCount; a++) {
        TrainArrival cur = g_trains[a];
        int b = a - 1;
        while (b >= 0 && g_trains[b].epoch > cur.epoch) {
          g_trains[b + 1] = g_trains[b];
          b--;
        }
        g_trains[b + 1] = cur;
      }

      g_trainFetchEpoch  = nowEpoch;
      g_lastTrainFetchMs = millis();
      g_haveTrainData    = true;
      progEnd(g_trainCount > 0 ? '*' : '0');
    }
  } else {
    Serial.printf("HTTP error: %d\n", httpCode);
    progEnd('X');
    showText("HTTP " + String(httpCode));
    blink(true);
    ESP.restart();  // oh well
  }
  http.end();
}

// The station name rides through, roofed over, mid the lead car of a two-car
// train built like the bus from roof and wheel glyphs, coupled with "--"; the
// second car gets two sets of doors.
// (Split literals: "\x03E" would parse as one hex escape.)
static void showTrainHeader() {
  scrollAcross("  [\x04\x03\x03\x03" "E B'WAY" "\x03\x03\x03\x04]--"
               "[\x04\x03\x08\x03\x03\x03\x03\x08\x03\x04]", 160);
}

// The whole train display pass: one "E B'WAY" train header, then every cached
// arrival (both directions, already sorted soonest-first) as "Fv YYmin" (~2s) /
// "Fv  NOW" when it's basically here -- the glyph after the F is the direction
// (down arrowhead "\|/" up top = downtown, up arrowhead "/|\" low = uptown).
// A single "NO F TRN" if nothing's running.
static bool showArrivals(long nowEpoch) {
  if (!g_haveTrainData) return false;
  showTrainHeader();

  if (g_trainCount == 0) {
    showFrame("NO F TRN", 1400);
    return true;
  }

  for (int i = 0; i < g_trainCount; i++) {
    long mins = (g_trains[i].epoch - nowEpoch + 30) / 60;
    char dirCh = (g_trains[i].dir == 'U') ? GLYPH_UP_CH : GLYPH_DOWN_CH;

    char frame[12];
    if (mins <= 0) {
      snprintf(frame, sizeof(frame), "F%c  NOW", dirCh);
    } else {
      if (mins > 99) mins = 99;
      snprintf(frame, sizeof(frame), "F%c %2ldmin", dirCh, mins);
    }
    showFrame(frame, 1300);
  }
  return true;
}

// With no NTP, the best "now" there is: the train feed's own clock, plus
// however long ago we fetched it.
long trainsClock() {
  return g_trainFetchEpoch + (long)((millis() - g_lastTrainFetchMs) / 1000);
}

const Feed trainsFeed = {"trains", showArrivals, [] { return g_haveTrainData; }, fetchTrains, 0};

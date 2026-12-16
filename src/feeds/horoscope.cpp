#include "feeds/feed.h"
#include <HTTPClient.h>

// --- Daily horoscope (novelty, not a real feed) -----------------------------
// freehoroscopeapi.com, no key needed. Paragraph-length prose per sign, same
// scrolling treatment as the weather conditions text. Only three signs are
// fetched -- Virgo, Capricorn, Aquarius -- and showHoroscope() below picks one
// of them at random each time it's called, rather than cycling through all
// three, so which sign shows up varies day to day.
#define HOROSCOPE_URL_BASE   "https://freehoroscopeapi.com/api/v1/get-horoscope/daily?day=TODAY&sign="
#define HOROSCOPE_REFETCH_MS 21600000   // 6h -- content only actually changes once/day

struct Horoscope {
  const char *sign;   // API param
  const char *label;  // display header
  String      text;
  bool        valid;
};
static Horoscope g_horoscopes[] = {
  {"virgo",     "VIRGO",     "", false},
  {"capricorn", "CAPRICORN", "", false},
  {"aquarius",  "AQUARIUS",  "", false},
};
#define NUM_HOROSCOPES (sizeof(g_horoscopes) / sizeof(g_horoscopes[0]))

static void fetchHoroscopes() {
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) {
    progBegin();

    HTTPClient http;
    http.setUserAgent(USER_AGENT);
    http.setConnectTimeout(4000);
    http.setTimeout(5000);
    http.begin(String(HOROSCOPE_URL_BASE) + g_horoscopes[i].sign);
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
      Serial.printf("HOROSCOPE %s HTTP %d\n", g_horoscopes[i].sign, code);
      http.end();
      progEnd('X');
      continue;
    }
    String payload = http.getString();
    http.end();

    JsonDocument filter;
    filter["data"]["horoscope"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
      Serial.printf("HOROSCOPE %s JSON parse error\n", g_horoscopes[i].sign);
      progEnd('X');
      continue;
    }

    g_horoscopes[i].text  = firstSentence(String(doc["data"]["horoscope"] | ""));
    g_horoscopes[i].valid = g_horoscopes[i].text.length() > 0;
    Serial.printf("HOROSCOPE %s: %s\n", g_horoscopes[i].sign,
        g_horoscopes[i].valid ? "ok" : "empty");
    progEnd(g_horoscopes[i].valid ? '*' : '0');
  }
}

// One randomly-picked sign's header then its horoscope's first sentence (scrolls,
// like WX conditions).
static bool showHoroscope(long) {
  int valid[NUM_HOROSCOPES];
  int numValid = 0;
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) {
    if (g_horoscopes[i].valid) valid[numValid++] = i;
  }
  if (numValid == 0) return false;

  Horoscope &h = g_horoscopes[valid[random(numValid)]];
  showHeader(h.label);
  showFadeFrame(h.text, 2500);
  return true;
}

static bool hasHoroscope() {
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) if (g_horoscopes[i].valid) return true;
  return false;
}

const Feed horoscopeFeed = {"horoscope", showHoroscope, hasHoroscope, fetchHoroscopes, HOROSCOPE_REFETCH_MS};

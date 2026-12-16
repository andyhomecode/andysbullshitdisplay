#include "feeds/feed.h"

// --- Daily horoscope (novelty, not a real feed) -----------------------------
// freehoroscopeapi.com, no key needed. Paragraph-length prose per sign, same
// scrolling treatment as the weather conditions text. Only HOROSCOPE_SIGNS are
// fetched, and showHoroscope() picks one of them at random each time it's
// called, rather than cycling through, so which sign shows up varies.
#define HOROSCOPE_URL_BASE   "https://freehoroscopeapi.com/api/v1/get-horoscope/daily?day=TODAY&sign="
#define HOROSCOPE_REFETCH_MS 21600000   // 6h -- content only actually changes once/day

#define NUM_HOROSCOPES (sizeof(HOROSCOPE_SIGNS) / sizeof(HOROSCOPE_SIGNS[0]))
static String g_horoscopes[NUM_HOROSCOPES];  // one per sign, "" until fetched

static void fetchHoroscopes() {
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) {
    JsonDocument filter;
    filter["data"]["horoscope"] = true;

    JsonDocument doc;
    if (!fetchJson({"HOROSCOPE", String(HOROSCOPE_URL_BASE) + HOROSCOPE_SIGNS[i]}, doc, &filter)) continue;

    g_horoscopes[i] = firstSentence(String(doc["data"]["horoscope"] | ""));
    Serial.printf("HOROSCOPE %s: %s\n", HOROSCOPE_SIGNS[i], g_horoscopes[i].length() ? "ok" : "empty");
  }
}

// One randomly-picked sign's header then its horoscope's first sentence (scrolls,
// like WX conditions).
static bool showHoroscope(long) {
  int valid[NUM_HOROSCOPES];
  int numValid = 0;
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) {
    if (g_horoscopes[i].length()) valid[numValid++] = i;
  }
  if (numValid == 0) return false;

  int i = valid[random(numValid)];
  String sign = HOROSCOPE_SIGNS[i];
  sign.toUpperCase();
  showHeader(sign);
  showFadeFrame(g_horoscopes[i], 2500);
  return true;
}

static bool hasHoroscope() {
  for (size_t i = 0; i < NUM_HOROSCOPES; i++) if (g_horoscopes[i].length()) return true;
  return false;
}

const Feed horoscopeFeed = {"horoscope", showHoroscope, hasHoroscope, fetchHoroscopes, HOROSCOPE_REFETCH_MS};

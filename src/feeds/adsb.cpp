#include "feeds/adsb.h"

#define ADSB_GAP_MS 1100

bool fetchAdsb(const char *tag, const String &url, JsonDocument &doc, const JsonDocument *filter) {
  static unsigned long lastMs = 0;
  static bool asked = false;
  unsigned long since = millis() - lastMs;
  if (asked && since < ADSB_GAP_MS) delay(ADSB_GAP_MS - since);
  asked = true;
  bool ok = fetchJson({tag, url, 4000}, doc, filter);
  lastMs = millis();
  return ok;
}

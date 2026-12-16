#pragma once
#include "feeds/feed.h"

// Asks one of the ADSB_* URLs in config.h about aircraft, for the plane and squawk feeds. It
// allows one request a second, so this waits its turn if the last was sooner.
bool fetchAdsb(const char *tag, const String &url, JsonDocument &doc, const JsonDocument *filter = nullptr);

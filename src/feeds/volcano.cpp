#include "feeds/feed.h"

// __     __    _
// \ \   / /__ | | ___ __ _ _ __   ___
//  \ \ / / _ \| |/ __/ _` | '_ \ / _ \ .
//   \ V / (_) | | (_| (_| | | | | (_) |
//    \_/ \___/|_|\___\__,_|_| |_|\___/
//
// US volcanoes above their normal alert level, from USGS: free, no key, ~2 KB.
#define VOLCANO_URL        "https://volcanoes.usgs.gov/hans-public/api/volcano/getElevatedVolcanoes"
#define VOLCANO_REFETCH_MS 3600000  // 1h
#define VOLCANO_MAX        12

struct Volcano {
  String name, color;  // "Great Sitkin", "ORANGE"
};
static Volcano g_volcanoes[VOLCANO_MAX];
static int     g_volcanoCount = 0;

static void fetchVolcanoes() {
  JsonDocument doc;
  if (!fetchJson({"VOLCANO", VOLCANO_URL}, doc)) return;
  int n = 0;
  for (JsonObjectConst v : doc.as<JsonArrayConst>()) {
    if (n == VOLCANO_MAX) break;
    g_volcanoes[n].name    = asciiFold(v["volcano_name"] | "");
    g_volcanoes[n++].color = v["color_code"] | "";
  }
  g_volcanoCount = n;
  Serial.printf("VOLCANO: %d restless\n", n);
}

// VOLCANO, a random one of them, its aviation color code.
static bool showVolcano(long) {
  if (!g_volcanoCount) return false;
  const Volcano &v = g_volcanoes[random(g_volcanoCount)];
  showHeader(center8("VOLCANO"));
  showFadeFrame(v.name, 2000);
  showFrame(center8(v.color), 2000);
  return true;
}

const Feed volcanoFeed = {"volcano", showVolcano, [] { return g_volcanoCount > 0; }, fetchVolcanoes, VOLCANO_REFETCH_MS};

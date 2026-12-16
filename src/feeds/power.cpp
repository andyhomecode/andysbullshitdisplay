#include "feeds/feed.h"

//  _   ___   __  ____
// | \ | \ \ / / |  _ \ _____      _____ _ __
// |  \| |\ V /  | |_) / _ \ \ /\ / / _ \ '__|
// | |\  | | |   |  __/ (_) \ V  V /  __/ |
// |_| \_| |_|   |_|   \___/ \_/\_/ \___|_|
//
// What's generating New York State's electricity right now, from the grid
// operator: free, no key, a CSV per day with a row per fuel every 5 min. Only
// the end of it is fetched. "Dual Fuel" plants burn gas or oil.
#define POWER_URL_BASE   "https://mis.nyiso.com/public/csv/rtfuelmix/"  // + 20261216rtfuelmix.csv
#define POWER_REFETCH_MS 600000  // 10 min

static String g_power;  // "GAS/OIL 52%  HYDRO 22%  ..."

static void fetchPower() {
  time_t now = time(nullptr);
  if (now < CLOCK_VALID) return;
  struct tm t;
  localtime_r(&now, &t);
  char day[12];
  strftime(day, sizeof(day), "%Y%m%d", &t);
  String csv;
  HttpRequest req("POWER", String(POWER_URL_BASE) + day + "rtfuelmix.csv");
  req.range = "bytes=-700";
  if (!fetchText(req, csv)) return;

  struct { const char *name; float mw; } fuel[] = {
    {"GAS/OIL", 0}, {"NUCLEAR", 0}, {"HYDRO", 0}, {"WIND", 0}, {"OTHER", 0}};
  // "12/16/2026 09:55:00,EST,Hydro,3653.0": keep the rows with the last one's time
  csv.trim();
  String stamp = csv.substring(csv.lastIndexOf('\n') + 1);
  stamp = stamp.substring(0, stamp.indexOf(','));
  float total = 0;
  for (int at = csv.indexOf(stamp + ","); stamp.length() && at >= 0; at = csv.indexOf(stamp + ",", at + 1)) {
    int c2 = csv.indexOf(',', csv.indexOf(',', at) + 1), c3 = csv.indexOf(',', c2 + 1);
    if (c2 < 0 || c3 < 0) break;
    String kind = csv.substring(c2 + 1, c3);
    float  mw   = atof(csv.c_str() + c3 + 1);
    int    k    = kind == "Dual Fuel" || kind == "Natural Gas" || kind == "Other Fossil Fuels" ? 0
                : kind == "Nuclear" ? 1 : kind == "Hydro" ? 2 : kind == "Wind" ? 3 : 4;
    fuel[k].mw += mw;
    total      += mw;
  }
  if (total <= 0) return;
  String line;
  for (int n = 0; n < 5; n++) {  // biggest first
    int top = 0;
    for (int i = 1; i < 5; i++) if (fuel[i].mw > fuel[top].mw) top = i;
    int pct = (int)roundf(100 * fuel[top].mw / total);
    if (pct < 1) break;
    if (line.length()) line += "  ";
    line += String(fuel[top].name) + " " + pct + "%";
    fuel[top].mw = -1;
  }
  g_power = line;
  Serial.printf("POWER: %s\n", g_power.c_str());
}

// NY POWER, then each source's share, biggest first.
static bool showPower(long) {
  if (!g_power.length()) return false;
  showHeader("NY POWER");
  showFadeFrame(g_power, 1500);
  return true;
}

const Feed powerFeed = {"power", showPower, [] { return g_power.length() > 0; }, fetchPower, POWER_REFETCH_MS};

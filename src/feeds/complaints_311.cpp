#include "feeds/feed.h"

//  _____ _ _
// |___ // / |
//   |_ \| | |
//  ___) | | |
// |____/|_|_|
//
// What the neighbors are complaining about: 311 calls in our zip over the last
// month, from NYC Open Data (free, no key; runs a day or two behind). Grouped
// by kind, so loud music counts once and the odd ones get their turn. Only
// kinds worth reading -- no leaks, boilers or people in trouble. No addresses.
#define C311_URL "https://data.cityofnewyork.us/resource/erm2-nwe9.json?$select=complaint_type%2Cdescriptor%2Cmax%28created_date%29%20as%20last&$group=complaint_type,descriptor&$order=last%20DESC&$limit=60&$where=incident_zip%3D%27" C311_ZIP "%27%20AND%20complaint_type%20in(" \
  "%27Noise%27,%27Noise%20-%20Residential%27,%27Noise%20-%20Commercial%27," \
  "%27Noise%20-%20Street%2FSidewalk%27,%27Noise%20-%20Vehicle%27,%27Noise%20-%20Park%27," \
  "%27Noise%20-%20Helicopter%27,%27Noise%20-%20House%20of%20Worship%27,%27Rodent%27," \
  "%27Panhandling%27,%27Urinating%20in%20Public%27,%27Drinking%27,%27Illegal%20Fireworks%27," \
  "%27Smoking%20or%20Vaping%27,%27Graffiti%27,%27Illegal%20Parking%27,%27Abandoned%20Vehicle%27," \
  "%27Abandoned%20Bike%27,%27Bike%2FRoller%2FSkate%27,%27Vendor%20Enforcement%27," \
  "%27Outdoor%20Dining%27,%27Food%20Poisoning%27,%27Food%20Establishment%27,%27Lost%20Property%27," \
  "%27Dirty%20Condition%27,%27Illegal%20Dumping%27,%27Animal%20in%20a%20Park%27," \
  "%27Unsanitary%20Animal%20Pvt%20Property%27," \
  "%27Special%20Projects%20Inspection%20Team%20(SPIT)%27,%27Street%20Condition%27," \
  "%27Obstruction%27,%27Mosquitoes%27,%27Illegal%20Animal%20Kept%20as%20Pet%27," \
  "%27Harboring%20Bees%2FWasps%27,%27Poison%20Ivy%27,%27Consumer%20Complaint%27," \
  "%27Taxi%20Complaint%27" \
  ")%20AND%20created_date%3E%27"
#define C311_REFETCH_MS 10800000  // 3h
#define C311_DAYS       30
#define C311_MAX        60        // the $limit above

struct Complaint {
  String text;
  long   day;  // days since 1970, local
};
static Complaint g_311[C311_MAX];
static int       g_311Count = 0;

static void fetch311() {
  time_t from = time(nullptr) - C311_DAYS * 86400L;
  if (from < 1600000000L) return;
  struct tm t;
  localtime_r(&from, &t);
  char since[16];
  strftime(since, sizeof(since), "%Y-%m-%d", &t);
  JsonDocument doc;
  if (!fetchJson({"311", String(C311_URL) + since + "%27"}, doc)) return;
  int n = 0;
  for (JsonObjectConst c : doc.as<JsonArrayConst>()) {
    if (n == C311_MAX) break;
    int y, m, d;
    if (sscanf(c["last"] | "", "%d-%d-%d", &y, &m, &d) != 3) continue;
    String type = asciiFold(c["complaint_type"] | ""), what = asciiFold(c["descriptor"] | "");
    if (type.startsWith("Special Projects")) type = "";  // a city team's name, not a complaint
    if (what == "N/A" || what == type) what = "";
    g_311[n].text  = type + (type.length() && what.length() ? " - " : "") + what;
    g_311[n++].day = daysFromCivil(y, m, d);
  }
  g_311Count = n;
  Serial.printf("311: %d kinds\n", n);
}

// 311, a random complaint, "2D AGO".
static bool show311(long nowEpoch) {
  if (!g_311Count) return false;
  const Complaint &c = g_311[random(g_311Count)];
  time_t now = (time_t)nowEpoch;
  struct tm t;
  localtime_r(&now, &t);
  long ago = daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) - c.day;
  showHeader(center8("311"));
  showFadeFrame(c.text, 2000);
  showFrame(center8(ago <= 0 ? String("TODAY") : String(ago) + "D AGO"), 1500);
  return true;
}

const Feed complaints311Feed = {"311", show311, [] { return g_311Count > 0; }, fetch311, C311_REFETCH_MS};

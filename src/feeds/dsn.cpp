#include "feeds/feed.h"

//  ____  ____  _   _
// |  _ \/ ___|| \ | |
// | | | \___ \|  \| |
// | |_| |___) | |\  |
// |____/|____/|_| \_|
//
// Who NASA's Deep Space Network is talking to: the feed behind the DSN Now
// page, ~8 KB of XML with a block per dish. Only signals marked active count.
// Dishes are numbered by site: DSS1x/2x Goldstone, 3x/4x Canberra, 5x/6x Madrid.
#define DSN_URL          "https://eyes.nasa.gov/dsn/data/dsn.xml"
#define DSN_REFETCH_MS   120000  // 2 min
#define DSN_MAX_CONTACTS 24

const char *const DSN_CRAFT[][2] = {  // anything else shows as its code
  {"ACE", "ACE"}, {"BEPI", "BepiColombo"}, {"CAPS", "CAPSTONE"},
  {"CGO", "Carruthers Observatory"}, {"CH2O", "Chandrayaan-2"}, {"CHDR", "Chandra"},
  {"DSCO", "DSCOVR"}, {"EM2", "Artemis II"}, {"EM3", "Artemis III"},
  {"EMM", "Hope Mars probe"}, {"ESCB", "ESCAPADE Blue"}, {"ESCG", "ESCAPADE Gold"},
  {"EURC", "Europa Clipper"}, {"GSSR", "Goldstone Radar"}, {"GTL", "Geotail"},
  {"HYB2", "Hayabusa2"}, {"IMAP", "IMAP"}, {"JNO", "Juno"},
  {"JWST", "Webb Telescope"}, {"KPLO", "Korean Moon orbiter"}, {"LRO", "Lunar Reconnaissance Orbiter"},
  {"LUCY", "Lucy"}, {"M01O", "Mars Odyssey"}, {"M20", "Perseverance"},
  {"MEX", "Mars Express"}, {"MMS1", "MMS 1"}, {"MMS2", "MMS 2"},
  {"MMS3", "MMS 3"}, {"MMS4", "MMS 4"}, {"MRO", "Mars Reconnaissance Orbiter"},
  {"MSL", "Curiosity"}, {"MVN", "MAVEN"}, {"NHPC", "New Horizons"},
  {"ORX", "OSIRIS-APEX"}, {"PSYC", "Psyche"}, {"RST", "Roman Telescope"},
  {"SOHO", "SOHO"}, {"SPP", "Parker Solar Probe"}, {"STA", "STEREO A"},
  {"SWFO", "SWFO-L1"}, {"TESS", "TESS"}, {"TGO", "Trace Gas Orbiter"},
  {"THB", "THEMIS B"}, {"THC", "THEMIS C"}, {"VGR1", "Voyager 1"},
  {"VGR2", "Voyager 2"}, {"WIND", "Wind"}, {"XMM", "XMM-Newton"},
};

struct DsnContact {
  String      craft;
  const char *site;
};
static DsnContact g_dsn[DSN_MAX_CONTACTS];
static int        g_dsnCount = 0;

static String dsnCraftName(const String &code) {
  for (const auto &c : DSN_CRAFT) if (code == c[0]) return c[1];
  return code;
}

static void fetchDsn() {
  String xml;
  if (!fetchText({"DSN", DSN_URL}, xml)) return;
  g_dsnCount = 0;
  const char *site = "";
  for (int at = xml.indexOf('<'); at >= 0; at = xml.indexOf('<', at + 1)) {
    int end = xml.indexOf('>', at);
    if (end < 0) break;
    bool dish = xml.startsWith("<dish ", at);
    if (!dish && !xml.startsWith("<upSignal ", at) && !xml.startsWith("<downSignal ", at)) continue;
    String tag = xml.substring(at, end);
    if (dish) {
      char tens = xmlAttr(tag, "name").charAt(3);  // "DSS43"
      site = tens <= '2' ? "GOLDSTONE" : tens <= '4' ? "CANBERRA" : "MADRID";
      continue;
    }
    String code = xmlAttr(tag, "spacecraft");
    if (xmlAttr(tag, "active") != "true" || !code.length() || code == "DSN" || code == "DSS") continue;
    String craft = dsnCraftName(code);
    bool dupe = false;  // a tag per band, and sometimes several dishes on one craft
    for (int i = 0; i < g_dsnCount; i++) if (g_dsn[i].craft == craft) dupe = true;
    if (!dupe && g_dsnCount < DSN_MAX_CONTACTS) g_dsn[g_dsnCount++] = {craft, site};
  }
  Serial.printf("DSN: %d contacts\n", g_dsnCount);
}

// NASA DSN, one of the spacecraft on the line, "VIA MADRID".
static bool showDsn(long) {
  if (!g_dsnCount) return false;
  const DsnContact &c = g_dsn[random(g_dsnCount)];
  showHeader("NASA DSN");
  showFadeFrame(c.craft, 2000);
  showFadeFrame(String("VIA ") + c.site, 1500);
  return true;
}

const Feed dsnFeed = {"dsn", showDsn, [] { return g_dsnCount > 0; }, fetchDsn, DSN_REFETCH_MS};

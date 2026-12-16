#include "feeds/feed.h"
#include "feeds/adsb.h"
#include "feeds/aircraft_names.h"

//   __ _  __| |___    | |__
//  / _` |/ _` / __|___| '_ \
// | (_| | (_| \__ \___| |_) |
//  \__,_|\__,_|___/   |_.__/
//
// The other half of the display. Between subway passes, if there's an airliner
// low over Brooklyn on final into LGA, show the northern-most one (the one
// closest to touchdown): flight, airline, origin, aircraft type.

#define ADSB_REFETCH_MS 20000         // planes move fast; poll sooner than the trains

// Where it's coming from: adsb.lol puts every route it knows in a little file of
// its own, refreshed daily -- ROUTES_URL "AA/AAL1389.json". Use those, not their
// routeset API. On 2026-12-16 half of that API's servers were dead or took ten
// seconds, and it had a plane from Raleigh to LGA going from Richmond to Detroit.
// (adsbdb.com was here first, and was often stale too: it had RPA5753 as
// JFK->CLE when it was really PIT->LGA.)
#define ROUTES_URL "https://vrs-standing-data.adsb.lol/routes/"

struct Plane {
  bool   valid = false;
  String callsign;              // trimmed, dot stripped: "AAL1389"
  String typeCode;              // ICAO type code: "A321"
  long   altFt = 0;
  String airline;               // resolved friendly name, or "" until looked up
  String origin;                // "MIA MIAMI", or "" if unknown / already at LGA
  bool   routeChecked = false;  // already resolved the route for this callsign?
  bool   goingElsewhere = false;  // the route has JFK or Newark in it, and not
                                   // LGA: hide this plane, don't just leave the origin off
};

static Plane g_plane;

// GET what's overhead and keep the northern-most A3 in the altitude band. Fills
// callsign / typeCode / altFt only -- the route lookup is separate. Returns
// false (and shows nothing) on any HTTP or JSON trouble: a missing plane must
// never take the subway clock down with it.
static bool fetchNorthernmostPlane(Plane &out) {
  JsonDocument doc;
  if (!fetchAdsb("ADS-B", ADSB_NEAR_URL, doc)) return false;

  JsonArray ac = doc["ac"];
  if (ac.isNull()) return false;

  float bestLat = -1000;
  JsonObject best;
  for (JsonObject a : ac) {
    if (String(a["category"] | "") != ADSB_CATEGORY) continue;

    // alt_baro is the string "ground" when parked -> coerces to 0, filtered out.
    long alt = a["alt_baro"] | 0L;
    if (alt <= 0) alt = a["alt_geom"] | 0L;
    if (alt < ADSB_ALT_MIN || alt > ADSB_ALT_MAX) continue;

    float lat = a["lat"] | -1000.0f;
    float lon = a["lon"] | -1000.0f;
    if (lat < BBOX_LAT_MIN || lat > BBOX_LAT_MAX ||
        lon < BBOX_LON_MIN || lon > BBOX_LON_MAX) continue;  // must be over Brooklyn

    if (lat > bestLat) {
      bestLat = lat;
      best = a;
    }
  }
  if (best.isNull()) return false;

  String cs = String(best["flight"] | "");
  cs.trim();
  if (cs.startsWith(".")) cs = cs.substring(1);  // ".N199UW" -> "N199UW"
  if (cs.isEmpty()) return false;

  long alt = best["alt_baro"] | 0L;
  if (alt <= 0) alt = best["alt_geom"] | 0L;

  out.valid    = true;
  out.callsign = cs;
  out.typeCode = String(best["t"] | "");
  out.altFt    = alt;
  return true;
}

static bool airportIs(JsonObjectConst ap, const char *iata) {
  return String(ap["iata"] | "") == iata || String(ap["icao"] | "") == String("K") + iata;
}

// Resolve airline + origin for p, and confirm it's actually LGA-bound. Airline
// name comes from the local table (short, offline). The airports come from the
// callsign's route file. The bounding box + altitude band this plane was already
// picked from (see fetchNorthernmostPlane()) also catches JFK finals over the
// same stretch of Brooklyn -- LGA and JFK can even share the same approach
// heading depending on the day's runway configuration, so geometry alone can't
// tell them apart. This is the disambiguator: if the route has JFK or Newark in
// it, and not LGA, p.goingElsewhere is set and the caller hides the plane
// instead of showing a wrong-airport arrival.
// A route with no New York airport at all is just wrong, so that plane's shown,
// with no origin. Same if there's no file for it or the network's out, by the
// same fails-open reasoning as capIsHighUrgency(): inconclusive data must not
// hide a real LGA arrival. Then routeChecked stays false, and the next pass
// tries again.
static void lookupRoute(Plane &p) {
  if (p.callsign.length() >= 3) {
    const char *name = airlineName(p.callsign.substring(0, 3));
    if (name) p.airline = name;
  }
  if (p.airline.isEmpty()) p.airline = "Unknown";

  JsonDocument doc;
  String url = String(ROUTES_URL) + p.callsign.substring(0, 2) + "/" + p.callsign + ".json";
  if (!fetchJson(HttpRequest("ROUTE", url, 4000), doc)) return;

  p.routeChecked = true;
  JsonArrayConst aps = doc["_airports"];
  bool lga = false, neighbor = false;
  for (JsonObjectConst ap : aps) {
    if (airportIs(ap, "LGA")) lga = true;
    if (airportIs(ap, "JFK") || airportIs(ap, "EWR")) neighbor = true;
  }
  if (!lga) {
    p.goingElsewhere = neighbor;
    return;
  }
  // walk back from the end to the last LGA entry that has a predecessor
  for (int i = aps.size() - 1; i >= 1; i--) {
    if (!airportIs(aps[i], "LGA")) continue;
    JsonObjectConst from = aps[i - 1];
    String fi = String(from["iata"] | "");
    if (fi.isEmpty()) break;
    String fc = String(from["location"] | "");
    p.origin = fc.isEmpty() ? fi : (fi + " " + fc);
    p.origin.toUpperCase();
    break;
  }
}

static void fetchPlane() {
  Plane p;
  if (fetchNorthernmostPlane(p)) {
    // still the same flight? keep what we already resolved for it --
    // checked by callsign, not g_plane.valid, so a callsign we already
    // goingElsewhere last cycle (and so hid) doesn't get re-queried
    // against routeset every 20s for as long as it lingers in the box.
    if (g_plane.callsign == p.callsign && p.callsign.length()) {
      p.airline         = g_plane.airline;
      p.origin          = g_plane.origin;
      p.routeChecked    = g_plane.routeChecked;
      p.goingElsewhere = g_plane.goingElsewhere;
    }
    g_plane = p;
    if (!g_plane.routeChecked) lookupRoute(g_plane);
    if (g_plane.goingElsewhere) g_plane.valid = false;  // e.g. actually JFK-bound
  } else {
    g_plane.valid = false;  // nobody on final in the bounding area
  }
}

// A jet flies in from the right, beacon flashing, towing AIRPLANE like a banner
// over the beach. Then the approach lights run along under it.
static void showJet() {
  const uint16_t HULL = ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2 | ALPHANUM_SEG_D;
  const uint16_t ROPE = ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2;
  const uint16_t JET[] = {
    ALPHANUM_SEG_L | ALPHANUM_SEG_G2 | ALPHANUM_SEG_D,  // nose
    HULL | ALPHANUM_SEG_M, HULL | ALPHANUM_SEG_L | ALPHANUM_SEG_N, HULL | ALPHANUM_SEG_M,
    HULL | ALPHANUM_SEG_K | ALPHANUM_SEG_B,             // tail
    ROPE, ROPE,
  };
  const int JET_LEN = sizeof(JET) / sizeof(JET[0]), BEACON = 2;
  const String banner = "AIRPLANE";

  const int GAP = 8;  // empty sky ahead of the nose, so the old text is gone before it shows up
  const int JET_AT = 8 + GAP;

  uint16_t reel[JET_AT + JET_LEN + 8] = {}, segs[8];  // what's up now, the gap, the jet, the banner
  glyphsOf(g_frame, reel);
  memcpy(reel + JET_AT, JET, sizeof(JET));
  glyphsOf(banner, reel + JET_AT + JET_LEN);

  fadeBrightnessBoth(BRIGHT_FULL, 8);
  for (int at = 1; at <= JET_AT + JET_LEN; at++) {
    memcpy(segs, reel + at, sizeof(segs));
    int beacon = JET_AT + BEACON - at;
    if (beacon >= 0 && beacon < 8 && at % 3 == 0) segs[beacon] |= ALPHANUM_SEG_DP;
    writeSegs(segs);
    delay(130);
  }
  g_frame = banner;
  delay(500);
  for (int i = 0; i < 24; i++) {
    writeRawFrame(banner, 7 - i % 8);
    delay(45);
  }
  writeRawFrame(banner);
  delay(400);
}

// One plane pass. Every field fades/slides in and out just like the train
// and bus frames, instead of snapping straight to the new text.
static bool showPlane(long) {
  const Plane &p = g_plane;
  showJet();

  // "AAL1389" -> "AAL 1389"; leave registrations / odd callsigns alone
  String flight = p.callsign;
  if (flight.length() > 3 &&
      isAlpha(flight[0]) && isAlpha(flight[1]) && isAlpha(flight[2])) {
    flight = flight.substring(0, 3) + " " + flight.substring(3);
  }
  showFadeFrame(flight, 3000);

  showFadeFrame(p.airline.length() ? p.airline : "Unknown");

  if (const char *type = aircraftName(p.typeCode))
    showFadeFrame(type);
  else if (p.typeCode.length())
    showFadeFrame(p.typeCode);

  if (p.altFt > 0) {
    char alt[16];
    snprintf(alt, sizeof(alt), "%ld FT", p.altFt);
    showFadeFrame(alt);
  }

  if (p.origin.length())
    showFadeFrame("FROM " + p.origin);

  // show the flight one last time before fading out, so the user can read it
  showFadeFrame(flight, 3000);
  return true;
}

const Feed planeFeed = {"plane", showPlane, [] { return g_plane.valid; }, fetchPlane, ADSB_REFETCH_MS};

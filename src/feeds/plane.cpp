#include "feeds/feed.h"
#include <HTTPClient.h>
#include "feeds/aircraft_names.h"

//   __ _  __| |___    | |__
//  / _` |/ _` / __|___| '_ \
// | (_| | (_| \__ \___| |_) |
//  \__,_|\__,_|___/   |_.__/
//
// The other half of the display. Between subway passes, if there's an airliner
// low over Brooklyn on final into LGA, show the northern-most one (the one
// closest to touchdown): flight, airline, origin, aircraft type.

// adsb.lol's free API; it needs a real User-Agent (see net/http.h).
#define ADSB_URL_BASE   "https://api.adsb.lol/v2/point/"
#define ADSB_REFETCH_MS 20000         // planes move fast; poll sooner than the trains

// adsb.lol's route lookup -- the same one the web GUI uses. POST a callsign +
// the plane's current lat/lng; it returns the airports and a `plausible` flag,
// and (being position-aware) resolves the right leg of multi-stop routes. It
// answers an empty 201 unless the request carries a Referer from an adsb.lol
// origin -- a soft anti-abuse gate, hence ROUTE_REFERER below. (adsbdb.com was
// tried here first but its callsign->route table is often stale/wrong -- e.g.
// it had RPA5753 as JFK->CLE when it was really PIT->LGA.)
#define ROUTE_URL      "https://api.adsb.lol/api/0/routeset"
#define ROUTE_REFERER  "https://adsb.lol/"

struct Plane {
  bool   valid = false;
  String callsign;              // trimmed, dot stripped: "AAL1389"
  String typeCode;              // ICAO type code: "A321"
  long   altFt = 0;
  float  lat = 0, lon = 0;      // last position -- fed to the route lookup
  String airline;               // resolved friendly name, or "" until looked up
  String origin;                // "MIA MIAMI", or "" if unknown / already at LGA
  bool   routeChecked = false;  // already resolved the route for this callsign?
  bool   confirmedNotLGA = false;  // routeset resolved a plausible route without
                                    // LGA in it (e.g. actually bound for JFK) --
                                    // this plane gets hidden, not just blank-origin
};

static Plane g_plane;

// GET adsb.lol and keep the northern-most A3 in the altitude band. Fills
// callsign / typeCode / altFt only -- the route lookup is separate. Returns
// false (and shows nothing) on any HTTP or JSON trouble: a missing plane must
// never take the subway clock down with it.
static bool fetchNorthernmostPlane(Plane &out) {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);            // adsb.lol 403s a generic UA
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(String(ADSB_URL_BASE) + ADSB_LAT + "/" + ADSB_LON + "/" + ADSB_RADIUS_NM);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("ADS-B HTTP %d\n", code);
    http.end();
    progEnd('X');
    return false;
  }
  String payload = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("ADS-B JSON parse error");
    progEnd('X');
    return false;
  }

  JsonArray ac = doc["ac"];
  if (ac.isNull()) { progEnd('0'); return false; }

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
  if (best.isNull()) { progEnd('0'); return false; }

  String cs = String(best["flight"] | "");
  cs.trim();
  if (cs.startsWith(".")) cs = cs.substring(1);  // ".N199UW" -> "N199UW"
  if (cs.isEmpty()) { progEnd('0'); return false; }

  long alt = best["alt_baro"] | 0L;
  if (alt <= 0) alt = best["alt_geom"] | 0L;

  out.valid    = true;
  out.callsign = cs;
  out.typeCode = String(best["t"] | "");
  out.altFt    = alt;
  out.lat      = best["lat"] | 0.0f;
  out.lon      = best["lon"] | 0.0f;
  progEnd('*');
  return true;
}

static bool airportIsLGA(JsonObjectConst ap) {
  return String(ap["iata"] | "") == "LGA" ||
         String(ap["icao"] | "") == "KLGA";
}

// Resolve airline + origin for p, and confirm it's actually LGA-bound. Airline
// name comes from the local table (short, offline). Origin + destination come
// from adsb.lol's routeset: POST the callsign plus the plane's current
// position, get back `_airports` and `plausible`. The bounding box + altitude
// band this plane was already picked from (see fetchNorthernmostPlane()) also
// catches JFK finals over the same stretch of Brooklyn -- LGA and JFK can even
// share the same approach heading depending on the day's runway configuration,
// so geometry alone can't tell them apart. This is the disambiguator: if the
// route resolves and plausibly does NOT include LGA, p.confirmedNotLGA is set
// and the caller hides the plane instead of showing a wrong-airport arrival.
// A route that fails to resolve (network hiccup, unplausible, unknown
// callsign) is NOT treated as "not LGA" -- same fails-open reasoning as
// capIsHighUrgency(): inconclusive data must not hide a real LGA arrival. On
// a transport error, routeChecked is left false so the next pass retries.
static void lookupRoute(Plane &p) {
  if (p.callsign.length() >= 3) {
    String icao3 = p.callsign.substring(0, 3);
    if (airlineLookup.count(icao3)) p.airline = airlineLookup[icao3];
  }
  if (p.airline.isEmpty()) p.airline = "Unknown";

  progBegin();

  char body[96];
  snprintf(body, sizeof(body),
           "{\"planes\":[{\"callsign\":\"%s\",\"lat\":%.4f,\"lng\":%.4f}]}",
           p.callsign.c_str(), p.lat, p.lon);

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(ROUTE_URL);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Referer", ROUTE_REFERER);   // routeset 201s empty without this
  int code = http.POST((uint8_t *)body, strlen(body));
  char pc = 'X';

  if (code == HTTP_CODE_OK) {                 // 201 == the Referer gate rejected us
    p.routeChecked = true;
    pc = '0';
    JsonDocument doc;
    if (!deserializeJson(doc, http.getString()) && (doc[0]["plausible"] | false)) {
      JsonArrayConst aps = doc[0]["_airports"];
      bool lgaFound = false;
      for (int i = aps.size() - 1; i >= 0; i--) {
        if (airportIsLGA(aps[i])) { lgaFound = true; break; }
      }
      if (!lgaFound) {
        p.confirmedNotLGA = true;  // plausible route, but not headed to LGA
      } else {
        // walk back from the end to the last LGA entry that has a predecessor
        for (int i = aps.size() - 1; i >= 1; i--) {
          if (!airportIsLGA(aps[i])) continue;
          JsonObjectConst from = aps[i - 1];
          String fi = String(from["iata"] | "");
          if (fi.isEmpty()) break;
          String fc = String(from["location"] | "");
          p.origin = fc.isEmpty() ? fi : (fi + " " + fc);
          p.origin.toUpperCase();
          pc = '*';
          break;
        }
      }
    }
  } else {
    Serial.printf("route HTTP %d (will retry)\n", code);
  }
  http.end();
  progEnd(pc);
}

static void fetchPlane() {
  Plane p;
  if (fetchNorthernmostPlane(p)) {
    // still the same flight? keep what we already resolved for it --
    // checked by callsign, not g_plane.valid, so a callsign we already
    // confirmedNotLGA last cycle (and so hid) doesn't get re-queried
    // against routeset every 20s for as long as it lingers in the box.
    if (g_plane.callsign == p.callsign && p.callsign.length()) {
      p.airline         = g_plane.airline;
      p.origin          = g_plane.origin;
      p.routeChecked    = g_plane.routeChecked;
      p.confirmedNotLGA = g_plane.confirmedNotLGA;
    }
    g_plane = p;
    if (!g_plane.routeChecked) lookupRoute(g_plane);
    if (g_plane.confirmedNotLGA) g_plane.valid = false;  // e.g. actually JFK-bound
  } else {
    g_plane.valid = false;  // nobody on final in the bounding area
  }
}

// One plane pass. Every field fades/slides in and out just like the train
// and bus frames, instead of snapping straight to the new text.
static bool showPlane(long) {
  const Plane &p = g_plane;
  showFrame("*PLANE*", 400);

  // "AAL1389" -> "AAL 1389"; leave registrations / odd callsigns alone
  String flight = p.callsign;
  if (flight.length() > 3 &&
      isAlpha(flight[0]) && isAlpha(flight[1]) && isAlpha(flight[2])) {
    flight = flight.substring(0, 3) + " " + flight.substring(3);
  }
  showFadeFrame(flight, 3000);

  showFadeFrame(p.airline.length() ? p.airline : "Unknown");

  if (icacoLookup.count(p.typeCode))
    showFadeFrame(icacoLookup[p.typeCode]);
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

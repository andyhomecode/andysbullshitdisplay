#pragma once
//  ____             __ _
// / ___|___  _ __  / _(_) __ _
//| |   / _ \| '_ \| |_| |/ _` |
//| |__| (_) | | | |  _| | (_| |
// \____\___/|_| |_|_| |_|\__, |
//                        |___/
//
// Everything you'd change to make this display yours: pins, where home is,
// which trains, buses, teams and alerts you care about. Anything that belongs
// to one API (its URL, how often to poll it) lives in that feed's file in
// feeds/. How often each feed shows is the weight table in feeds/schedule.cpp.
//
// Keys go in include/secrets.h, never here -- this file is on GitHub.

#define VERSION "10.4"

// What it calls itself, to the sites it asks for data (some refuse to answer
// strangers) and on the setup page. If you fork this, point them at your copy.
#define PROJECT_NAME "andysbullshitdisplay"
#define PROJECT_URL  "https://github.com/andyhomecode/andysbullshitdisplay"

// API keys live in include/secrets.h -- gitignored, compiled in, never on
// GitHub (see include/secrets.h.example). Build still works without it; any
// feature that needs a key just stays dark.
#if __has_include("secrets.h")
  #include "secrets.h"
#endif
#ifndef BUSTIME_API_KEY
  #define BUSTIME_API_KEY ""
#endif
#ifndef NTFY_TOPIC
  #define NTFY_TOPIC ""
#endif

// STR(HOME_LAT) -> "40.7168", to build URLs out of the numbers below.
#define STR_(x) #x
#define STR(x)  STR_(x)

// --- Hardware --------------------------------------------------------------
#define SDA 9
#define SCL 18
#define DISPLAY_LEFT_ADDR  0x70
#define DISPLAY_RIGHT_ADDR 0x71

// --- Wi-Fi ---------------------------------------------------------------------
// The network it opens when it can't join yours, so you can give it a new one.
// Up to 8 characters, so the display can show it whole.
#define SETUP_NETWORK "BULLSHIT"

// --- Home --------------------------------------------------------------------
// Plain decimal numbers, nothing after them: they get pasted into URLs too.
#define HOME_LAT 40.7168
#define HOME_LON -73.9861
#define HOME_TZ  "EST5EDT,M3.2.0,M11.1.0"  // POSIX time zone, DST rules included

// --- Display -----------------------------------------------------------------
#define BRIGHTNESS 15          // 0-15

// Night dimming: midnight to 6am local, everything's at its dimmest. Needs
// NTP (and the TZ set after it); before that it's never night.
#define NIGHT_START_HOUR 0
#define NIGHT_END_HOUR   6

// Random feeds shown per cycle, after the alerts and the other always-on ones.
#define RANDOM_FEEDS_PER_CYCLE 3

// --- Trains --------------------------------------------------------------------
// Stop IDs come from the MTA GTFS feed; East Broadway on the F is "F16".
// In the response, "N" is northbound (uptown / Manhattan- & Queens-bound) and
// "S" is southbound (downtown / Brooklyn-bound). We show both.
#define STOP_ID        "F16"
#define NUM_TRAINS     3      // how many upcoming trains to show, per direction

// --- Buses -----------------------------------------------------------------------
// One row per stop. `linePrefix` keeps only matching routes at that stop
// (stops carry more than one line); `disp` is the short route tag shown on
// every arrival frame ("M14 12mn" / "M9 12min").
#define BUS_MAX         3            // arrivals shown per stop
struct BusFeed {
  const char *stopRef;
  const char *linePrefix;
  const char *disp;
};
const BusFeed BUS_FEEDS[] = {
  { "401150", "M14A", "M14" },  // Grand St/Clinton St, W -> Abingdon Sq
  { "404287", "M9",   "M9"  },  // Essex St/East Broadway, W -> Battery Pk City
};

// --- Citi Bike ------------------------------------------------------------------
// Clinton St & Grand St got split into two docks at some point: the original
// rack (capacity 54) and a smaller overflow rack added later right next to it
// (short_name "5303.06_", capacity 15) -- both show up separately in GBFS, so
// we track both station_ids and add them together.
const char *const CITIBIKE_STATION_IDS[] = {
  "66dbc420-0aca-11e7-82f6-3863bb44ef7c",  // main rack, capacity 54
  "2098714441479661752",                    // overflow rack, capacity 15
};

// --- Weather, water and air -----------------------------------------------------
// NWS needs a one-time https://api.weather.gov/points/{lat},{lon} lookup to
// turn home into these two: the nearest observation station (KNYC is Central
// Park) and the forecast grid point.
#define NWS_STATION     "KNYC"
#define NWS_GRIDPOINT   "OKX/34,42"
#define WXFC_PERIODS    2             // how many forecast periods to show
#define NOAA_STATION    "8518750"     // tides and water temperature: The Battery, NY
#define AQI_BLINK       101           // "unhealthy for sensitive groups" and worse
#define UV_SHOW_MIN     6.0f          // "high" and up

// --- Planes -----------------------------------------------------------------------
// Who to ask. adsb.fi is free, with no key, for personal use. These services
// tend to copy each other's API, so moving to another is usually just this:
// adsb.lol, say, is "https://api.adsb.lol/v2/point/" ADSB_LAT "/" ADSB_LON "/"
// ADSB_RADIUS_NM -- but only 500 requests a day, and we'd like thousands.
#define ADSB_NEAR_URL   "https://opendata.adsb.fi/api/v3/lat/" ADSB_LAT "/lon/" ADSB_LON "/dist/" ADSB_RADIUS_NM
#define ADSB_SQUAWK_URL "https://opendata.adsb.fi/api/v2/sqk/"  // + the code

// We fetch a disc (there's no bbox endpoint), then keep only aircraft
// inside a lat/lon box over Brooklyn -- the disc alone reaches the Hudson
// corridor west of Manhattan, so LGA arrivals coming up the river were sneaking
// in. Box: roughly Greenpoint down to Green-Wood, East River across to East NY.
#define ADSB_LAT        "40.6875"     // disc centre (central Brooklyn)
#define ADSB_LON        "-73.9845"
#define ADSB_RADIUS_NM  "6"           // wide enough to cover the box + margin
#define BBOX_LAT_MIN    40.61f        // over-Brooklyn box
#define BBOX_LAT_MAX    40.74f
#define BBOX_LON_MIN   -73.99f        // East River / Brooklyn waterfront -- cuts Manhattan & the Hudson
#define BBOX_LON_MAX   -73.85f
#define ADSB_CATEGORY   "A3"          // A3 == large aircraft (75k-300k lb): airliners
#define ADSB_ALT_MIN    800           // ft -- on final, low over Brooklyn
#define ADSB_ALT_MAX    5000          // ft
#define SQK_RADIUS_MI   150.0f        // emergency squawks this close to home

// Airports whose delays we show (FAA codes).
const char *const FAA_AIRPORTS[] = {"EWR", "LGA", "JFK"};

// --- Sky --------------------------------------------------------------------------
#define AURORA_KP       7.0f          // geomagnetic storm strong enough to see it from here
#define ISS_OVERHEAD_KM 400.0f        // "roughly overhead", not a real horizon calc

// --- Tokyo ------------------------------------------------------------------------
#define EQ_REF_LAT      35.7528       // Kita City (Kita-ku) ward office -- distance and
#define EQ_REF_LON      139.7336      // direction are measured from here, and it's the local weather
#define EQ_MIN_MAG      4.5f
#define EQ_MAX_AGE_S    86400         // 24 h

// --- New Paltz --------------------------------------------------------------------
// Any USGS site that reports depth to water (wells) or gauge height (rivers):
// https://waterdata.usgs.gov/. Names are the headers, dots tucked in, so 8 columns.
#define WELL_SITE       "USGS-414429074052001"  // SUNY New Paltz, U-1620
#define WELL_NAME       "N.P. WELL"
#define RIVER_SITE      "USGS-01371500"         // Wallkill River at Gardiner
#define RIVER_NAME      "WALLKILL"

// --- Neighbors --------------------------------------------------------------------
#define C311_ZIP        "10002"

// --- Sports -----------------------------------------------------------------------
// The path is the team's page on espn.com, API style; `abbr` is what ESPN calls
// them on the scoreboard, to tell us from them.
struct Team {
  const char *label;  // the header, up to 8 characters
  const char *path;
  const char *abbr;
};
const Team TEAMS[] = {
  {"LIBERTY",  "basketball/wnba/teams/ny", "NY"},
  {"KNICKS",   "basketball/nba/teams/ny",  "NY"},
  {"METS",     "baseball/mlb/teams/nym",   "NYM"},
  {"YANKEES",  "baseball/mlb/teams/nyy",   "NYY"},
  {"NATS",     "baseball/mlb/teams/wsh",   "WSH"},
  {"COMMNDRS", "football/nfl/teams/wsh",   "WSH"},
};

// --- Horoscopes --------------------------------------------------------------------
const char *const HOROSCOPE_SIGNS[] = {"virgo", "capricorn", "aquarius"};

// --- Sonos ------------------------------------------------------------------------
// Show what's playing in these rooms, however they're grouped. If they're
// playing different things, the first one wins.
const char *const SONOS_ROOMS[] = { "Living Room", "Dining Room" };

// --- Messages (ntfy.sh; the topic is in secrets.h) --------------------------------
#define NTFY_SHOW_S     (12L * 3600)   // stop showing a message this long after it's sent
#define NTFY_URGENT_S   3600L          // ...and an urgent one

// --- Countdowns -------------------------------------------------------------------
// In countdowns/. 0 turns one off.
#define SHOW_RETIREMENT 1
#define SHOW_GTA        1
#define SHOW_CHRISTMAS  1    // every year, Dec 1 to 25
#define SHOW_NEW_YEAR   1    // every year, Dec 26 to Jan 1

// --- Demos ------------------------------------------------------------------------
// Things to play once at boot, when Wi-Fi's up and the clock is set, to check
// them on the real display. Leave them off in anything you commit.
#define DEMO_FEEDS ""           // feeds by name: "voyager,dsn,311", or "all"
#define DEMO_LOOP 0             // keep playing those, over and over, until it's flashed again
#define DEMO_TRANSITIONS 0      // every transition and highlight, by name
#define DEMO_COUNTDOWNS 0       // every phase of every countdown that's on, parties and all
#define DEMO_NIGHT_DIM 0        // treat every hour as night

#pragma once
//  _____             _
// |  ___|__  ___  __| |___
// | |_ / _ \/ _ \/ _` / __|
// |  _|  __/  __/ (_| \__ \ .
// |_|  \___|\___|\__,_|___/
//
// A feed is one thing the display can show. Each lives in its own .cpp here,
// keeps its data in static globals, and exports one Feed. To add one:
//   1. write feeds/yours.cpp, ending in `const Feed yourFeed = {...};`
//   2. declare it at the bottom of this file
//   3. give it a row in feeds/schedule.cpp
// This header brings in everything a feed normally needs.
#include <Arduino.h>
#include <ArduinoJson.h>
#include <time.h>
#include "config.h"
#include "display/display.h"
#include "display/loading_clock.h"
#include "display/transitions.h"
#include "net/http.h"
#include "settings.h"
#include "util/geo.h"
#include "util/text_utils.h"
#include "util/time_utils.h"

struct Feed {
  const char   *name;                // for the serial log and DEMO_FEEDS
  bool          (*show)(long nowEpoch);  // draws from the cache; false if it drew nothing
  bool          (*has)();            // anything to draw? nullptr = always
  void          (*fetch)();          // refills the cache; nullptr = nothing to fetch
  unsigned long refetchMs;           // at most this often; 0 = fetch() gates itself
};

extern const Feed airFeed;             // air.cpp
extern const Feed airportsFeed;        // airports.cpp
extern const Feed asteroidFeed;        // asteroid.cpp
extern const Feed auroraFeed;          // aurora.cpp
extern const Feed bitcoinFeed;         // quotes.cpp
extern const Feed busesFeed;           // buses.cpp
extern const Feed citibikeFeed;        // citibike.cpp
extern const Feed co2Feed;             // co2.cpp
extern const Feed complaints311Feed;   // complaints_311.cpp
extern const Feed daylightFeed;        // daylight.cpp
extern const Feed debtFeed;            // debt.cpp
extern const Feed deepThoughtsFeed;    // deep_thoughts.cpp
extern const Feed dsnFeed;             // dsn.cpp
extern const Feed fireballFeed;        // fireball.cpp
extern const Feed forecastFeed;        // weather.cpp
extern const Feed holidayFeed;         // holidays.cpp
extern const Feed horoscopeFeed;       // horoscope.cpp
extern const Feed hurricaneFeed;       // hurricane.cpp
extern const Feed icebergFeed;         // iceberg.cpp
extern const Feed issFeed;             // iss.cpp
extern const Feed jpHolidayFeed;       // holidays.cpp
extern const Feed launchFeed;          // launch.cpp
extern const Feed magic8Feed;          // magic8.cpp
extern const Feed mathQuizFeed;        // math_quiz.cpp
extern const Feed microSeasonsFeed;    // micro_seasons.cpp
extern const Feed moonFeed;            // moon.cpp
extern const Feed newsFeed;            // news.cpp
extern const Feed ntfyFeed;            // ntfy.cpp
extern const Feed ntfyUrgentFeed;      // ntfy.cpp
extern const Feed nwsAlertFeed;        // nws_alert.cpp
extern const Feed oemAlertFeed;        // oem_alert.cpp
extern const Feed philosophyFeed;      // philosophy.cpp
extern const Feed planeFeed;           // plane.cpp
extern const Feed powerFeed;           // power.cpp
extern const Feed quakeFeed;           // quake.cpp
extern const Feed riverFeed;           // river.cpp
extern const Feed solsticesFeed;       // solstices.cpp
extern const Feed sonosFeed;           // sonos.cpp
extern const Feed southPoleFeed;       // south_pole.cpp
extern const Feed sportsFeed;          // sports.cpp
extern const Feed squawkFeed;          // squawk.cpp
extern const Feed stocksFeed;          // quotes.cpp
extern const Feed sunFeed;             // sun.cpp
extern const Feed tideFeed;            // tide.cpp
extern const Feed tokyoFeed;           // tokyo.cpp
extern const Feed trainsFeed;          // trains.cpp
extern const Feed uvFeed;              // air.cpp
extern const Feed volcanoFeed;         // volcano.cpp
extern const Feed voyagerFeed;         // voyager.cpp
extern const Feed waterFeed;           // water.cpp
extern const Feed wellFeed;            // well.cpp
extern const Feed wikipediaFeed;       // wikipedia.cpp
extern const Feed wordFeed;            // word.cpp
extern const Feed wxNowFeed;           // weather.cpp
extern const Feed yenFeed;             // quotes.cpp

// "Now" when NTP never answered; see trains.cpp.
long trainsClock();

#include "feeds/feed.h"

//     _        _                 _     _
//    / \   ___| |_ ___ _ __ ___ (_) __| |
//   / _ \ / __| __/ _ \ '__/ _ \| |/ _` |
//  / ___ \\__ \ ||  __/ | | (_) | | (_| |
// /_/   \_\___/\__\___|_|  \___/|_|\__,_|
//
// The closest asteroid flyby in the next week, from NASA/JPL's close-approach
// API -- free, no key, ~1 KB. dist-max=0.05 au (~19 lunar distances) and
// sort=dist&limit=1 hand back just the nearest one. Size is estimated from
// its absolute magnitude H assuming a typical 14% albedo -- good to within a
// factor of two or so, which is all a "~50m wide" needs.
#define CAD_URL         "https://ssd-api.jpl.nasa.gov/cad.api?dist-max=0.05&date-min=now&date-max=%2B7&sort=dist&limit=1"
#define CAD_REFETCH_MS  21600000      // 6h

struct Asteroid {
  String name;        // "2019 AS2"
  float  mi    = 0;   // miss distance
  int    sizeM = 0;   // estimated diameter
  long   epoch = 0;   // time of closest approach, UTC
  bool   valid = false;
};
static Asteroid g_rock;

// "2026-Oct-02 19:28" -> UTC epoch (JPL's TDB is ~1 min off UTC; close enough).
static long cadTimeToEpoch(const char *cd) {
  int Y, D, h, m;
  char mon[4];
  if (sscanf(cd, "%d-%3s-%d %d:%d", &Y, mon, &D, &h, &m) < 5) return 0;
  const char *p = strstr("JanFebMarAprMayJunJulAugSepOctNovDec", mon);
  if (!p) return 0;
  int Mo = (p - "JanFebMarAprMayJunJulAugSepOctNovDec") / 3 + 1;
  return daysFromCivil(Y, Mo, D) * 86400L + h * 3600L + m * 60L;
}

static void fetchAsteroid() {
  progBegin();
  String payload;
  if (!httpGet("CAD", CAD_URL, payload)) {
    progEnd('X');
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("CAD JSON parse error");
    progEnd('X');
    return;
  }

  // fields: des, orbit_id, jd, cd, dist, dist_min, dist_max, v_rel, v_inf, t_sigma_f, h
  JsonArray row = doc["data"][0];
  g_rock.valid = false;
  if (!row.isNull()) {
    float au = atof(row[4] | "0");
    float H  = atof(row[10] | "30");
    g_rock.name  = String(row[0] | "");
    g_rock.mi    = au * MI_PER_AU;
    g_rock.sizeM = (int)roundf(3551930.0f * powf(10.0f, -H / 5.0f));  // 1329 km / sqrt(0.14)
    g_rock.epoch = cadTimeToEpoch(row[3] | "");
    g_rock.valid = g_rock.name.length() && g_rock.epoch > 0;
  }
  Serial.printf("CAD: %s\n", g_rock.valid ? g_rock.name.c_str() : "(none within range)");
  progEnd(g_rock.valid ? '*' : '0');
}

// Asteroid, its name, how big, how close, and when.
static bool showAsteroid(long nowEpoch) {
  if (!g_rock.valid) return false;
  char frame[16];
  showHeader("Asteroid");
  showFadeFrame(g_rock.name, 1500);
  snprintf(frame, sizeof(frame), "%dm wide", g_rock.sizeM);
  showFadeFrame(frame, 1500);
  if (g_rock.mi < 1000000.0f) snprintf(frame, sizeof(frame), "%dK mi", (int)(g_rock.mi / 1000.0f));
  else                        snprintf(frame, sizeof(frame), "%.1fM mi", g_rock.mi / 1000000.0f);
  showFrame(frame, 1500);
  showFrame(daysAwayText(g_rock.epoch, nowEpoch), 1500);
  return true;
}

const Feed asteroidFeed = {"asteroid", showAsteroid, [] { return g_rock.valid; }, fetchAsteroid, CAD_REFETCH_MS};

#include "feeds/feed.h"

//   ____ ___ ____
//  / ___/ _ \___ \
// | |  | | | |__) |
// | |__| |_| / __/
//  \____\___/_____|
//
// Atmospheric CO2 at Mauna Loa, from NOAA GML's daily record. The file is
// ~570 KB going back to 1974, but the server honors Range requests, so we ask
// for just the last 300 bytes and read the final line:
// "  2026   9  30  2026.7452    425.81".
#define CO2_URL         "https://gml.noaa.gov/webdata/ccgg/trends/co2/co2_daily_mlo.txt"
#define CO2_REFETCH_MS  43200000      // 12h -- it updates daily
#define CO2_PREINDUSTRIAL 280.0f      // ppm, the usual pre-1750 baseline

static float g_co2 = -1;

static void fetchCo2() {
  progBegin();
  String tail;
  if (!httpGet("CO2", CO2_URL, tail, "bytes=-300")) {
    progEnd('X');
    return;
  }
  tail.trim();
  String line = tail.substring(tail.lastIndexOf('\n') + 1);
  int Y, Mo, D;
  float dec, ppm;
  if (sscanf(line.c_str(), "%d %d %d %f %f", &Y, &Mo, &D, &dec, &ppm) == 5 && ppm > 0) {
    g_co2 = ppm;
    Serial.printf("CO2: %.2f ppm (%d-%02d-%02d)\n", ppm, Y, Mo, D);
    progEnd('*');
  } else {
    Serial.printf("CO2: can't parse \"%s\"\n", line.c_str());
    progEnd('X');
  }
}

static bool showCo2(long) {
  if (g_co2 < 0) return false;
  showNoiseFrame(center8("**CO2**"), 1300);  // scrambles in...
  noiseMorph(g_frame, "        ", -1);         // ...and back out
  g_frame = "        ";
  char frame[40];
  snprintf(frame, sizeof(frame), "%.1fppm", g_co2);
  showFrame(frame, 1500);
  snprintf(frame, sizeof(frame), "+%d%% over pre-industrial",
           (int)roundf((g_co2 / CO2_PREINDUSTRIAL - 1) * 100));
  showFadeFrame(frame, 1500);
  return true;
}

const Feed co2Feed = {"co2", showCo2, [] { return g_co2 > 0; }, fetchCo2, CO2_REFETCH_MS};

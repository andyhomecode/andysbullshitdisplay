#include "feeds/feed.h"

//  _                           _
// | |    __ _ _   _ _ __   ___| |__
// | |   / _` | | | | '_ \ / __| '_ \
// | |__| (_| | |_| | | | | (__| | | |
// |_____\__,_|\__,_|_| |_|\___|_| |_|
//
// The next rocket launch anywhere, from The Space Devs' Launch Library 2 --
// free, no key, ~1 KB with limit=1&mode=list. The free tier allows 15
// requests an hour, so this polls hourly. Names come as
// "Falcon 9 Block 5 | Crew-13": rocket before the bar, mission after.
#define LAUNCH_URL         "https://ll.thespacedevs.com/2.3.0/launches/upcoming/?limit=1&mode=list"
#define LAUNCH_REFETCH_MS  3600000    // 1h

struct Launch {
  String rocket;      // "Falcon 9"
  String mission;     // "Crew-13"
  long   net = 0;     // scheduled liftoff, UTC
  bool   valid = false;
};
static Launch g_launch;

static void fetchLaunch() {
  progBegin();
  String payload;
  if (!httpGet("LAUNCH", LAUNCH_URL, payload)) {
    progEnd('X');
    return;
  }
  JsonDocument filter;
  filter["results"][0]["name"] = true;
  filter["results"][0]["net"]  = true;
  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.println("LAUNCH JSON parse error");
    progEnd('X');
    return;
  }

  JsonObject r = doc["results"][0];
  String name  = asciiFold(String(r["name"] | ""));
  long   net   = isoToEpoch(r["net"] | "");
  if (!name.length() || !net) {
    progEnd('0');
    return;  // keep the last one
  }
  int bar = name.indexOf(" | ");
  g_launch.rocket  = bar < 0 ? String("") : name.substring(0, bar);
  g_launch.mission = bar < 0 ? name : name.substring(bar + 3);
  int block = g_launch.rocket.indexOf(" Block");  // "Falcon 9 Block 5" -> "Falcon 9"
  if (block > 0) g_launch.rocket = g_launch.rocket.substring(0, block);
  g_launch.net   = net;
  g_launch.valid = true;
  Serial.printf("LAUNCH: %s / %s at %ld\n", g_launch.rocket.c_str(), g_launch.mission.c_str(), net);
  progEnd('*');
}

// Hidden once it's an hour past liftoff, until the next fetch moves on.
static bool hasLaunch() {
  long now = (long)time(nullptr);
  return g_launch.valid && (now < CLOCK_VALID || now < g_launch.net + 3600);
}

// Launch, the mission, the rocket, then a T-minus countdown.
static bool showLaunch(long nowEpoch) {
  if (!hasLaunch()) return false;
  showHeader("Launch");
  showFadeFrame(g_launch.mission, 1500);
  if (g_launch.rocket.length()) showFadeFrame(g_launch.rocket, 1500);

  if (nowEpoch > CLOCK_VALID) {
    long d = g_launch.net - nowEpoch;
    char frame[16];
    if (d < 0)               snprintf(frame, sizeof(frame), "T+%ldm", -d / 60);
    else if (d >= 2 * 86400) snprintf(frame, sizeof(frame), "T-%ldd", d / 86400);
    else if (d >= 3600)      snprintf(frame, sizeof(frame), "T-%ldh%02ldm", d / 3600, (d % 3600) / 60);
    else                     snprintf(frame, sizeof(frame), "T-%ldm", d / 60);
    showFrame(frame, 1500);
  }
  return true;
}

const Feed launchFeed = {"launch", showLaunch, hasLaunch, fetchLaunch, LAUNCH_REFETCH_MS};

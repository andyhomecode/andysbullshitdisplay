// Plays feeds on a PC, through the same code the display runs. tools/preview
// builds and runs it:
//
//   tools/preview --list
//   tools/preview voyager dsn
//   tools/preview --play "wx now"
//   tools/preview --record recordings/today all
//
// Only the hardware is fake (see host.cpp): the requests are real, unless
// you replay saved ones.
#ifndef PIO_UNIT_TESTING

#include <fstream>
#include <sys/stat.h>
#include <vector>
#include "display/display.h"
#include "feeds/feed.h"
#include "feeds/schedule.h"
#include "host.h"

static const char *USAGE =
  "Usage: preview [options] <feed>...    (or \"all\", or \"cycle\" for one whole pass)\n"
  "\n"
  "  --list          the feeds' names\n"
  "  --play          animate in the terminal, at full speed\n"
  "  --big           draw each frame's segments\n"
  "  --log           print the feeds' Serial output too\n"
  "  --at <time>     pretend it's this local time: 2026-12-25T09:00\n"
  "  --seed <n>      same random picks every run\n"
  "  --record <dir>  save every reply, with the time and seed...\n"
  "  --replay <dir>  ...and run again from those, with no network\n"
  "  --sonos <ip>    a Sonos speaker on your network, for the sonos feed\n";

static int usage(const char *problem) {
  if (problem) fprintf(stderr, "%s\n\n", problem);
  fputs(USAGE, stderr);
  return 2;
}

int main(int argc, char **argv) {
  setenv("TZ", HOME_TZ, 1);
  tzset();

  struct timespec now;
  clock_gettime(CLOCK_REALTIME, &now);
  long epoch = now.tv_sec;
  unsigned long seed = now.tv_sec;
  bool atGiven = false;

  std::vector<String> names;
  for (int i = 1; i < argc; i++) {
    String a = argv[i];
    if (!a.startsWith("--")) { names.push_back(a); continue; }
    if (a == "--list") {
      for (size_t f = 0; const char *feed = nameAt(f); f++) puts(feed);
      return 0;
    }
    if (a == "--play") { g_hostDraw = DRAW_PLAY; continue; }
    if (a == "--big")  { g_hostDraw = DRAW_BIG; continue; }
    if (a == "--log")  { g_hostLog = true; continue; }
    if (a == "--help") return usage(nullptr);

    if (++i >= argc) return usage((a + " needs a value, or isn't an option").c_str());
    String v = argv[i];
    if (a == "--at") {
      struct tm t = {};
      if (sscanf(v.c_str(), "%d-%d-%dT%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min) != 5)
        return usage("--at looks like 2026-12-25T09:00");
      t.tm_year -= 1900;
      t.tm_mon -= 1;
      t.tm_isdst = -1;
      epoch = mktime(&t);
      atGiven = true;
    } else if (a == "--seed") {
      seed = v.toInt();
    } else if (a == "--record") {
      g_hostNet = NET_RECORD;
      g_hostNetDir = v;
      mkdir(v.c_str(), 0755);
    } else if (a == "--replay") {
      g_hostNet = NET_REPLAY;
      g_hostNetDir = v;
    } else if (a == "--sonos") {
      g_hostSonosIp = v;
    } else {
      return usage(("No such option: " + a).c_str());
    }
  }
  if (names.empty()) return usage(nullptr);

  // A recording carries its own time and seed, so a replay matches it exactly
  // (unless it was given another time).
  std::string conditions = (g_hostNetDir + "/when").c_str();
  if (g_hostNet == NET_RECORD) std::ofstream(conditions) << epoch << " " << seed << "\n";
  if (g_hostNet == NET_REPLAY) {
    long at;
    if (!(std::ifstream(conditions) >> at >> seed)) return usage(("No recording in " + g_hostNetDir).c_str());
    if (!atGiven) epoch = at;
  }

  hostSetEpoch(epoch);
  displayBegin();

  int status = 0;
  for (const String &name : names) {
    bool known = false;
    if (name == "cycle") {
      randomSeed(seed);
      puts("cycle");
      runCycle();
      hostFinishFrame();
      continue;
    }
    for (size_t f = 0; const char *feed = nameAt(f); f++) {
      if (name != "all" && name != feed) continue;
      known = true;
      hostSetEpoch(epoch);
      randomSeed(seed);
      g_hostFeed = feed;
      if (g_hostDraw != DRAW_PLAY) printf("%s\n", feed);
      playAt(f);
      hostFinishFrame();
      blink(false);
    }
    if (!known) {
      fprintf(stderr, "No feed called \"%s\"; try --list\n", name.c_str());
      status = 2;
    }
  }
  return status;
}

#endif

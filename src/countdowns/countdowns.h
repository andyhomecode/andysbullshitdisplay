#pragma once
// Countdowns to one particular day, with as much fuss as the display can make.
//
// A countdown is a list of phases, in order: what to show until when. It's
// over when the last one ends. Retirement and GTA VI are two to copy. To add
// one:
//   1. write countdowns/yours.cpp, ending in `const Countdown yours = {...};`
//   2. declare it at the bottom of this file
//   3. give it a row in feeds/schedule.cpp, and an on/off switch in config.h
//      and settings.h
#include "feeds/feed.h"
#include "display/transitions.h"

struct LocalTime { int year, month, day, hour, minute; };

// Minutes on the local clock since 1970, so two of them can be subtracted.
long localMinutes(const LocalTime &t);
long localMinutes(long epoch);

struct Phase {
  LocalTime until;           // it's on until this minute, local
  int       oneIn;           // shows one cycle in this many; 1 = all of them
  bool      takeover;        // it's all there is: no feeds, no fetches
  void    (*show)(long now); // now is in localMinutes()
};

struct Countdown {
  const char  *name;       // for tools/preview and DEMO_FEEDS
  const bool  *enabled;    // its switch in settings
  const Phase *phases;
  size_t       numPhases;
};

// The phase it's in; nullptr if it's over, off, or the clock isn't set yet.
const Phase *currentPhase(const Countdown &c, long nowEpoch);

extern const Countdown retirementCountdown;  // retirement.cpp
extern const Countdown gtaCountdown;         // gta.cpp

// --- Things a phase can show -----------------------------------------------------

// Every transition there is, bringing in each of `frames` in turn. Takes a while.
void showParty(const char *const frames[], int n, const char *banner);
// Lands `to` over whatever's showing through a random transition.
void landRandomly(const String &to);

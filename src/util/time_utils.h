#pragma once
//  _   _
// | |_(_)_ __ ___   ___
// | __| | '_ ` _ \ / _ \
// | |_| | | | | | |  __/
//  \__|_|_| |_| |_|\___|
//
// The feeds hand us absolute timestamps like "2026-09-07T14:30:47-04:00", so
// we need to know "now" to turn them into a countdown. Every `epoch` here and
// in the feeds is UTC seconds; setup() sets TZ, so localtime_r() is local to
// HOME_TZ.
#include <Arduino.h>

// An epoch below this means NTP hasn't set the clock yet.
#define CLOCK_VALID 1700000000L

long daysFromCivil(int y, int m, int d);   // days since 1970-01-01
long isoToEpoch(const char *iso);  // 0 if it can't be parsed
String hhmmAmPm(long epoch);        // "6-42am", local
String daysAwayText(long epoch, long nowEpoch);  // "Today", "Tomorrow", "in 3d"
long nowNyWallSec(long utcEpoch);  // local wall-clock seconds, on the daysFromCivil() axis

// Fires true the first time it's called, then again once every intervalMs --
// replaces the hand-copied "static lastMs + static first" pair each feed's
// refetch gate used to carry.
struct RefetchTimer {
  unsigned long lastMs = 0;
  bool first = true;
  bool due(unsigned long intervalMs) {
    if (!first && millis() - lastMs < intervalMs) return false;
    first = false;
    lastMs = millis();
    return true;
  }
};

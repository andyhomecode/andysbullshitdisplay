#include "countdowns/countdowns.h"

long localMinutes(const LocalTime &t) {
  return daysFromCivil(t.year, t.month, t.day) * 1440L + t.hour * 60 + t.minute;
}

long localMinutes(long epoch) { return nowNyWallSec(epoch) / 60; }

const Phase *currentPhase(const Countdown &c, long nowEpoch) {
  if (!*c.enabled || nowEpoch < CLOCK_VALID) return nullptr;
  long now = localMinutes(nowEpoch);
  for (size_t i = 0; i < c.numPhases; i++) {
    if (now < localMinutes(c.phases[i].until)) return &c.phases[i];
  }
  return nullptr;
}

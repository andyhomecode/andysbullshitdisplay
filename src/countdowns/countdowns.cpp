#include "countdowns/countdowns.h"

long localMinutes(const LocalTime &t) {
  return daysFromCivil(t.year, t.month, t.day) * 1440L + t.hour * 60 + t.minute;
}

long localMinutes(long epoch) { return nowNyWallSec(epoch) / 60; }

static int yearOf(long minutes) {
  long days = minutes / 1440;
  int y = 1970 + days / 366;
  while (daysFromCivil(y + 1, 1, 1) <= days) y++;
  return y;
}

long phaseEnd(const Phase &p, long now) {
  LocalTime until = p.until;
  if (until.year == EVERY_YEAR) until.year = yearOf(now);
  return localMinutes(until);
}

const Phase *currentPhase(const Countdown &c, long nowEpoch) {
  if (!*c.enabled || nowEpoch < CLOCK_VALID) return nullptr;
  long now = localMinutes(nowEpoch);
  for (size_t i = 0; i < c.numPhases; i++) {
    const Phase &p = c.phases[i];
    if (now < phaseEnd(p, now)) return p.show ? &p : nullptr;
  }
  return nullptr;
}

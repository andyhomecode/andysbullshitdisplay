#include "feeds/feed.h"

//  __  __
// |  \/  | ___   ___  _ __
// | |\/| |/ _ \ / _ \| '_ \
// | |  | | (_) | (_) | | | |
// |_|  |_|\___/ \___/|_| |_|
//
// Moon phase, computed locally from a known reference new moon and the
// average synodic month length -- no network fetch needed. Good to about a
// day's accuracy, plenty for a novelty display.
#define MOON_REFERENCE_EPOCH 947182440L    // 2000-01-06 18:14 UTC, a known new moon
#define MOON_SYNODIC_DAYS    29.530588853  // average new-moon-to-new-moon length

// Days since the last new moon, in [0, MOON_SYNODIC_DAYS).
static double moonPhaseDays(long nowEpoch) {
  double days  = (nowEpoch - MOON_REFERENCE_EPOCH) / 86400.0;
  double phase = fmod(days, MOON_SYNODIC_DAYS);
  if (phase < 0) phase += MOON_SYNODIC_DAYS;
  return phase;
}

static const char *moonPhaseName(double phase) {
  static const char *names[] = {
    "New Moon", "Waxing Crescent", "First Quarter", "Waxing Gibbous",
    "Full Moon", "Waning Gibbous", "Last Quarter", "Waning Crescent",
  };
  int idx = ((int)round(phase / MOON_SYNODIC_DAYS * 8.0)) % 8;
  return names[idx];
}

static bool showMoonPhase(long nowEpoch) {
  double phase = moonPhaseDays(nowEpoch);
  fadeInOut(center8("Moon"));
  showFadeFrame(moonPhaseName(phase), 2200);

  // Whichever of new/full moon is closer, counting forward from today --
  // full moon sits half a synodic month after new moon, so both "days
  // until" figures are just that offset's distance from the current phase,
  // wrapped forward into the next cycle if it's already past this month's.
  double half       = MOON_SYNODIC_DAYS / 2.0;
  double daysToNew   = fmod(MOON_SYNODIC_DAYS - phase, MOON_SYNODIC_DAYS);
  double daysToFull  = fmod(half - phase + MOON_SYNODIC_DAYS, MOON_SYNODIC_DAYS);

  char frame[10];
  if (daysToNew <= daysToFull) {
    snprintf(frame, sizeof(frame), "New %dd", (int)round(daysToNew));
  } else {
    snprintf(frame, sizeof(frame), "Full %dd", (int)round(daysToFull));
  }
  showFrame(frame, 1300);
  return true;
}

const Feed moonFeed = {"moon", showMoonPhase, nullptr, nullptr, 0};

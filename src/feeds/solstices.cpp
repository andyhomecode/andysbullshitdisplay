#include "feeds/feed.h"

//  ____
// / ___|  ___  __ _ ___  ___  _ __  ___
// \___ \ / _ \/ _` / __|/ _ \| '_ \/ __|
//  ___) |  __/ (_| \__ \ (_) | | | \__ \
// |____/ \___|\__,_|___/\___/|_| |_|___/
//
// Countdown to the next equinox or solstice. No network: Meeus, Astronomical
// Algorithms ch. 27, table 27.C (mean equinoxes/solstices, years 2000-3000),
// which lands within ~10 minutes of the real moment -- plenty for a day count.

// k: 0 March equinox, 1 June solstice, 2 September equinox, 3 December solstice.
static long seasonEpoch(int year, int k) {
  static const double c[4][5] = {
    {2451623.80984, 365242.37404,  0.05169, -0.00411, -0.00057},
    {2451716.56767, 365241.62603,  0.00325,  0.00888, -0.00030},
    {2451810.21715, 365242.01767, -0.11575,  0.00337,  0.00078},
    {2451900.05952, 365242.74049, -0.06223, -0.00823,  0.00032},
  };
  const double *a = c[k];
  double Y   = (year - 2000) / 1000.0;
  double jde = a[0] + Y * (a[1] + Y * (a[2] + Y * (a[3] + Y * a[4])));
  return (long)((jde - 2440587.5) * 86400.0);  // Julian day -> Unix epoch
}

// The season about to start, then how many days off it is.
static bool showSeasons(long nowEpoch) {
  if (nowEpoch < CLOCK_VALID) return false;
  static const char *const NAMES[4] = {"Spring", "Summer", "Autumn", "Winter"};
  time_t t = (time_t)nowEpoch;
  struct tm now;
  localtime_r(&t, &now);
  long today = daysFromCivil(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday);

  for (int y = now.tm_year + 1900; y <= now.tm_year + 1901; y++) {
    for (int k = 0; k < 4; k++) {
      time_t e = (time_t)seasonEpoch(y, k);
      struct tm te;
      localtime_r(&e, &te);
      long d = daysFromCivil(te.tm_year + 1900, te.tm_mon + 1, te.tm_mday) - today;
      if (d < 0) continue;
      scrollAcross("* Season *");
      showFrame(NAMES[k], 1300);
      char frame[12];
      if (d == 0)      snprintf(frame, sizeof(frame), "Today!");
      else if (d == 1) snprintf(frame, sizeof(frame), "Tomorrow");
      else             snprintf(frame, sizeof(frame), "%ld days", d);
      showFrame(frame, 1500);
      return true;
    }
  }
  return false;
}

const Feed solsticesFeed = {"seasons", showSeasons, nullptr, nullptr, 0};

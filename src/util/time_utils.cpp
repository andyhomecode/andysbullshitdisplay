#include "util/time_utils.h"
#include <string.h>  // strchr, for isoToEpoch
#include <time.h>

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's
// algorithm). Avoids timegm(), which isn't declared in this newlib config.
long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  int yoe = (int)(y - era * 400);
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + doe - 719468L;
}

// Parse an ISO-8601 timestamp into a UTC epoch. Handles a trailing "Z", a
// numeric "+HH:MM" / "-HH:MM" offset, and optional fractional seconds
// ("...:09.967-04:00" -- BusTime sends these; the MTA/NWS feeds don't).
// Returns 0 if it can't be parsed.
long isoToEpoch(const char *iso) {
  if (iso == nullptr || iso[0] == '\0') return 0;

  int Y, Mo, D, h, m, s;
  if (sscanf(iso, "%d-%d-%dT%d:%d:%d", &Y, &Mo, &D, &h, &m, &s) < 6) return 0;

  long utc = daysFromCivil(Y, Mo, D) * 86400L + h * 3600L + m * 60L + s;

  // Find the zone designator: scan past the time (and any ".fff") to the first
  // 'Z' / '+' / '-' after the 'T'.
  const char *t = strchr(iso, 'T');
  if (t) {
    const char *z = t + 1;
    while (*z && *z != 'Z' && *z != '+' && *z != '-') z++;
    if (*z == '+' || *z == '-') {
      int tzh = 0, tzm = 0;
      if (sscanf(z + 1, "%d:%d", &tzh, &tzm) >= 1) {
        long offset = (long)tzh * 3600 + (long)tzm * 60;
        utc += (*z == '-') ? offset : -offset;  // "14:30-04:00" is 18:30 UTC
      }
    }
  }
  return utc;
}

// Epoch -> "6-42am", NY local, via the TZ set up in setup() -- always <=7
// chars, so this never needs to scroll.
String hhmmAmPm(long epoch) {
  time_t t = (time_t)epoch;
  struct tm tmLocal;
  localtime_r(&t, &tmLocal);
  int h = tmLocal.tm_hour % 12;
  if (h == 0) h = 12;
  char buf[8];
  snprintf(buf, sizeof(buf), "%d-%02d%s", h, tmLocal.tm_min, tmLocal.tm_hour < 12 ? "am" : "pm");
  return String(buf);
}

// NY-local day count from now until epoch: "Today", "Tomorrow", "in 3d".
String daysAwayText(long epoch, long nowEpoch) {
  time_t a = (time_t)epoch, b = (time_t)nowEpoch;
  struct tm ta, tb;
  localtime_r(&a, &ta);
  localtime_r(&b, &tb);
  long d = daysFromCivil(ta.tm_year + 1900, ta.tm_mon + 1, ta.tm_mday) -
           daysFromCivil(tb.tm_year + 1900, tb.tm_mon + 1, tb.tm_mday);
  if (d <= 0) return "Today";
  if (d == 1) return "Tomorrow";
  return "in " + String(d) + "d";
}

// "Now", in the same wall-clock arithmetic space as g_tides[].wallSec.
long nowNyWallSec(long utcEpoch) {
  time_t t = (time_t)utcEpoch;
  struct tm tmLocal;
  localtime_r(&t, &tmLocal);
  return daysFromCivil(tmLocal.tm_year + 1900, tmLocal.tm_mon + 1, tmLocal.tm_mday) * 86400L +
         tmLocal.tm_hour * 3600L + tmLocal.tm_min * 60L + tmLocal.tm_sec;
}

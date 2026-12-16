// Replaces the C library's time(), so the feeds' "now" can be any moment, and
// moves with delay(). In C because C++ is fussier about redeclaring it.
#include <time.h>

long g_hostEpoch = 0;

time_t time(time_t *out) {
  if (out) *out = g_hostEpoch;
  return g_hostEpoch;
}

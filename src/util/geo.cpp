#include "util/geo.h"
#include <math.h>

float haversineKm(float lat1, float lon1, float lat2, float lon2) {
  const float R = 6371.0f;  // km
  float dLat = (lat2 - lat1) * DEG_TO_RAD;
  float dLon = (lon2 - lon1) * DEG_TO_RAD;
  float a = sinf(dLat / 2) * sinf(dLat / 2) +
            cosf(lat1 * DEG_TO_RAD) * cosf(lat2 * DEG_TO_RAD) *
                sinf(dLon / 2) * sinf(dLon / 2);
  return R * 2 * atan2f(sqrtf(a), sqrtf(1 - a));
}

// Initial compass bearing from (lat1,lon1) to (lat2,lon2), 0-360.
float bearingDeg(float lat1, float lon1, float lat2, float lon2) {
  float phi1 = lat1 * DEG_TO_RAD, phi2 = lat2 * DEG_TO_RAD;
  float dLon = (lon2 - lon1) * DEG_TO_RAD;
  float y = sinf(dLon) * cosf(phi2);
  float x = cosf(phi1) * sinf(phi2) - sinf(phi1) * cosf(phi2) * cosf(dLon);
  float deg = atan2f(y, x) * RAD_TO_DEG;
  if (deg < 0) deg += 360;
  return deg;
}

// Nearest 8-point compass letter(s) for a bearing.
const char *compass8(float deg) {
  static const char *pts[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int idx = ((int)((deg + 22.5f) / 45.0f)) % 8;
  return pts[idx];
}

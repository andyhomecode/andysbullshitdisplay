#pragma once
#include <Arduino.h>

#define MI_PER_KM 0.621371f
#define MI_PER_AU 92955807.0f

// Great-circle distance.
float haversineKm(float lat1, float lon1, float lat2, float lon2);
// Initial compass bearing from point 1 to point 2, 0-360.
float bearingDeg(float lat1, float lon1, float lat2, float lon2);
// Nearest 8-point compass letter(s) for a bearing: "NE".
const char *compass8(float deg);

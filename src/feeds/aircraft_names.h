#pragma once
#include <Arduino.h>

// ICAO codes -> friendly names; nullptr for one that isn't in the table.
const char *airlineName(const String &icao);   // "AAL" -> "American"
const char *aircraftName(const String &icao);  // "A321" -> "Airbus A321"

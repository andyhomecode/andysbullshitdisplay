#pragma once
#include <Arduino.h>
#include <map>

// ICAO airline + aircraft-type codes -> friendly names.
extern std::map<String, String> airlineLookup;  // "AAL" -> "American"
extern std::map<String, String> icacoLookup;    // "A321" -> "Airbus A321"

void initLookups();  // once, from setup()

#pragma once
// --- CAP alert vocabulary (shared by NWS + NYC OEM) -------------------------
// Both feeds are Common Alerting Protocol messages under the hood -- NWS as
// CAP-in-GeoJSON, NYC OEM as raw CAP XML -- and share the same severity/
// urgency enums straight from the CAP v1.2 spec
// (https://docs.oasis-open.org/emergency/cap/v1.2/CAP-v1.2-os.html):
// severity in {Extreme,Severe,Moderate,Minor,Unknown}, urgency in
// {Immediate,Expected,Future,Past,Unknown}. See tools/nyc_oem_test.py for the
// full source citations.
#include <Arduino.h>

struct CapAlert {
  String event;
  String headline;
  String severity;
  String urgency;
  String certainty;
  String category;  // CAP <category> -- OEM only; see capIsHighUrgency() below
  long   sent = 0;  // CAP <sent> as a UTC epoch, 0 if missing -- OEM only
};

// Worth interrupting for? See cap.cpp for what gets filtered, and why.
bool capIsHighUrgency(const CapAlert &a);

// A blinking source tag, then the event held steady. For any urgent alert, CAP
// or not. Does nothing if event is empty.
void showAlert(const char *source, const String &event);

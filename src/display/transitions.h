#pragma once
//  _____                    _ _   _
// |_   _| __ __ _ _ __  ___(_) |_(_) ___  _ __  ___
//   | || '__/ _` | '_ \/ __| | __| |/ _ \| '_ \/ __|
//   | || | | (_| | | | \__ \ | |_| | (_) | | | \__ \ .
//   |_||_|  \__,_|_| |_|___/_|\__|_|\___/|_| |_|___/
//
// Ways to get from one 8-column frame to another, segment by segment, and
// highlights to run over a frame that's already up. All of them block until
// they're done and leave the display on `to`; the caller sets g_frame.
#include "display/display.h"

struct Transition {
  const char *name;
  void (*run)(const String &from, const String &to);
};
extern const Transition TRANSITIONS[];
extern const size_t NUM_TRANSITIONS;

// Effects over a frame that's already showing, like the quake shake.
struct Highlight {
  const char *name;
  void (*run)(const String &text);
};
extern const Highlight HIGHLIGHTS[];
extern const size_t NUM_HIGHLIGHTS;

// A feed's header: lands through a random transition, and gets an arrow shot
// through it if it fills all 8 columns.
void showHeader(const String &text, int holdMs = 1300);
// showFadeFrame(), but the first 8 columns scramble in through static.
void showNoiseFrame(String text, int holdMs = 2000);

void noiseMorph(const String &from, const String &to, int dotCol, int steps = 12, int stepMs = 35);
void shutterMorph(const String &from, const String &to, bool up, int stepMs = 40);
void pistonMorph(const String &from, const String &to, const int startStep[8], int stepMs = 30, bool up = true);
void pistons(const String &from, const String &to, int order);
void wipeVertical(const String &from, const String &to, bool up, int stepMs = 70);
void wipeMorph(const String &from, const String &to, bool leftToRight, int stepMs = 12);
void waveMorph(const String &from, const String &to, bool leftToRight, int stepMs = 14);
void segmentMorph(const String &from, const String &to, int totalMs = 1800);
void rippleMorph(const String &from, const String &to, int stepMs = 60);
void glitchFlash(const String &from, const String &to, bool speedUp);
void arrowHighlight(const String &text, bool leftToRight, int stepMs = 55);

// Segment-level helpers for building more of them.
uint16_t randomSegs(float density);
void glyphsOf(const String &s, uint16_t g[8]);

void demoTransitions();

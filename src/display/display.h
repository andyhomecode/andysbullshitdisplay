#pragma once
//      _ _           _
//   __| (_)___ _ __ | | __ _ _   _
//  / _` | / __| '_ \| |/ _` | | | |
// | (_| | \__ \ |_) | | (_| | |_| |
//  \__,_|_|___/ .__/|_|\__,_|\__, |
//             |_|            |___/
//
// Everything that touches the LED hardware directly. Two verbs: write* does
// one immediate raw write (no delay); show* holds, fades, slides, scrolls or
// blinks before returning -- that's what the feeds should call.
#include <Arduino.h>
#include "config.h"
#include "display/glyphs.h"
#include "settings.h"

// Backpack brightness levels (HT16K33 supports 0-15).
#define BRIGHT_FULL (settings.brightness)  // parked frame
#define BRIGHT_DIM   1   // while a frame fades/scrolls in
#define BRIGHT_MIN   0   // dimmest still-lit level -- the loading clock

// What's currently parked on the 8 columns, so the next frame can scroll the
// old data out to the left while the new data scrolls in from the right. Code
// that draws with write* sets this to whatever it leaves up.
extern String g_frame;
extern uint8_t g_bright;  // current level; see display.cpp

void displayBegin();  // once, from setup()

// --- The ones a feed normally uses ---------------------------------------------

// One frame of up to 8 columns: fades down, slides in, fades back up, holds.
void showFrame(String next, int holdMs, int stepMs = 45);

// showFrame(), then marquees whatever runs past 8 columns. Use it for any text
// that might not fit.
void showFadeFrame(String text, int holdMs = 2000, int stepMs = 45, int marqueeMs = 200);

// Pads text to exactly 8 columns, centered; cuts it at 8.
String center8(const String &s);

// Centers a short tag (<= 7 columns) and jiggles it -- the quake banner.
void shakeText(const String &s, int holdMs = 1200);
// Dims and brightens whatever is showing.
void pulse();
// Hardware blink on or off. Blink tags, not text someone has to read.
void blink(bool blinkOn);

// Snaps text straight in, scrolling if it is long. Header tags only.
void showText(String text, int dpLocation = -1, int holdMs = 2000);

// Rides in from the right at full brightness and parks its last 8 columns.
void scrollIn(const String &text, int stepMs = 110);
// scrollIn(), but all the way through and off the left.
void scrollAcross(const String &text, int stepMs = 110);
// Fades up in place, holds, fades out to blank.
void fadeInOut(const String &text, int holdMs = 900);

// --- Building blocks --------------------------------------------------------------

// showFrame() without the fade up or the hold.
void slideIn(String next, int stepMs = 45);
// Scrolls the part of text past its first 8 columns, which are already up.
void marqueeRest(const String &text, int marqueeMs = 200);
// Raw segment bitmasks for all 8 columns, immediately.
void writeSegs(const uint16_t segs[8]);
// The first 8 characters of text, immediately; dPLocation lights one dot.
void writeRawFrame(String text, int dPLocation = -1);
void setBrightnessBoth(uint8_t b);
// Ramps to a level, one step per stepMs.
void fadeBrightnessBoth(int to, int stepMs);
bool isNight();

// No night dimming while one of these is around, for a party past midnight.
struct StayUp {
  StayUp();
  ~StayUp();
};

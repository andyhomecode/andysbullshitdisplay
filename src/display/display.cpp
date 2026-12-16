#include "display/display.h"
#include <time.h>
#include "util/time_utils.h"

// instantiate the two i2c LED controllers
static Adafruit_AlphaNum4 alpha4_1 = Adafruit_AlphaNum4();
static Adafruit_AlphaNum4 alpha4_0 = Adafruit_AlphaNum4();

void displayBegin() {
  // setup the LED displays by device number
  alpha4_0.begin(DISPLAY_LEFT_ADDR);   // first one
  alpha4_1.begin(DISPLAY_RIGHT_ADDR);  // 2nd one

  alpha4_0.clear();
  alpha4_1.clear();
  setBrightnessBoth(BRIGHT_FULL);
}

// Raw segment bitmasks for all 8 columns -> both backpacks (columns 0-3 on
// the first, 4-7 on the second).
void writeSegs(const uint16_t segs[8]) {
  for (int i = 0; i < 4; i++) {
    alpha4_0.writeDigitRaw(i, segs[i]);
    alpha4_1.writeDigitRaw(i, segs[i + 4]);
  }
  alpha4_0.writeDisplay();
  alpha4_1.writeDisplay();
}

// First 8 characters of text (short text is blank-padded), with the decimal
// point lit on column dPLocation (-1 = none).
void writeRawFrame(String text, int dPLocation) {
  uint16_t segs[8];
  for (int i = 0; i < 8; i++) {
    segs[i] = glyphFor(i < (int)text.length() ? text.charAt(i) : ' ');
    if (i == dPLocation) segs[i] |= ALPHANUM_SEG_DP;
  }
  writeSegs(segs);
}


// What's currently parked on the 8 columns, so the next frame can scroll the
// old data out to the left while the new data scrolls in from the right.
String g_frame = "        ";

// Actual current backpack brightness, so fades start from where we really are
// (e.g. the dim loading clock) instead of snapping to full first.
uint8_t g_bright = BRIGHT_FULL;

static bool g_stayUp = false;
StayUp::StayUp()  { g_stayUp = true;  setBrightnessBoth(g_bright); }
StayUp::~StayUp() { g_stayUp = false; setBrightnessBoth(g_bright); }

// Is it between nightStartHour and nightEndHour? Never, until NTP has set the clock.
bool isNight() {
  if (g_stayUp) return false;
#if DEMO_NIGHT_DIM
  return true;
#endif
  time_t t = time(nullptr);
  if (t < CLOCK_VALID) return false;
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  int h = tmNow.tm_hour, from = settings.nightStartHour, to = settings.nightEndHour;
  return from <= to ? h >= from && h < to : h >= from || h < to;  // "10pm to 6" wraps
}

// g_bright keeps the requested level, so fades still take their usual time;
// only what reaches the backpacks is capped at night.
void setBrightnessBoth(uint8_t b) {
  g_bright = b;
  uint8_t hw = isNight() && b > BRIGHT_MIN ? BRIGHT_MIN : b;
  alpha4_0.setBrightness(hw);
  alpha4_1.setBrightness(hw);
}

// Ramp from the current brightness to `to`, one level per stepMs.
void fadeBrightnessBoth(int to, int stepMs) {
  int dir = (to >= g_bright) ? 1 : -1;
  for (int b = g_bright; b != to; b += dir) {
    setBrightnessBoth(b);
    delay(stepMs);
  }
  setBrightnessBoth(to);
}

// Fade down to dim, then scroll the current frame out to the left while
// (the first 8 columns of) `next` slides in from the right. Leaves it parked,
// still dim -- callers decide what brightness to settle at.
void slideIn(String next, int stepMs) {
  next = next.substring(0, 8);
  while (next.length() < 8) next += " ";

  fadeBrightnessBoth(BRIGHT_DIM, 8);

  String buf = g_frame + next;  // 16 columns: old data | new data
  for (int i = 1; i <= 8; i++) {
    writeRawFrame(buf.substring(i, i + 8), -1);
    delay(stepMs);
  }
  g_frame = next;
}

// slideIn(), then fade back up to full and hold for holdMs.
void showFrame(String next, int holdMs, int stepMs) {
  slideIn(next, stepMs);
  fadeBrightnessBoth(BRIGHT_FULL, 14);
  delay(holdMs);
}


void showText(String text, int dpLocation, int holdMs) {
  if (text.length() <= 8) {
    writeRawFrame(text, dpLocation);
    delay(holdMs);
  } else {
    // Show first 8 characters
    writeRawFrame(text.substring(0, 8), dpLocation);
    delay(holdMs);

    // Scroll until the last character is in the right-most position
    for (int i = 1; i <= text.length() - 8; i++) {
      String frame = text.substring(i, i + 8);
      writeRawFrame(frame, -1);  // No decimal point during scroll
      delay(200);  // Delay between scroll frames
    }
    delay(1000);  // Pause for 1 second at the end
  }
}


// Marquee whatever's past text's first 8 columns across at full brightness,
// then hold the tail a second. No-op for text that already fits.
void marqueeRest(const String &text, int marqueeMs) {
  if (text.length() <= 8) return;
  for (int i = 1; i <= text.length() - 8; i++) {
    writeRawFrame(text.substring(i, i + 8), -1);
    delay(marqueeMs);
  }
  g_frame = text.substring(text.length() - 8);
  delay(1000);
}

// A banner that rides in from past the right edge at full brightness,
// pushing whatever was showing ahead of it, and parks its last 8 columns.
void scrollIn(const String &text, int stepMs) {
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  String buf = g_frame + text;
  for (int i = 1; i <= (int)buf.length() - 8; i++) {
    writeRawFrame(buf.substring(i, i + 8), -1);
    delay(stepMs);
  }
  g_frame = buf.substring(buf.length() - 8);
}

// scrollIn(), but all the way through and off the left. Leaves the display
// blank for the next frame to slide in.
void scrollAcross(const String &text, int stepMs) {
  scrollIn(text + "        ", stepMs);
}

// A banner that fades up in place, holds, and fades back out, leaving the
// display blank. (Brightness 0 is still lit, hence the blank frames.)
void fadeInOut(const String &text, int holdMs) {
  fadeBrightnessBoth(0, 8);
  writeRawFrame(text, -1);
  fadeBrightnessBoth(BRIGHT_FULL, 40);
  delay(holdMs);
  fadeBrightnessBoth(0, 40);
  g_frame = "        ";
  writeRawFrame(g_frame, -1);
}

// Like showFrame(), but for content that can run longer than 8 columns
// (plane details, alert text, forecast text, ...): fade down, slide the
// first 8 columns in, fade back up and hold -- then, if there's more text,
// keep marqueeing it across at full brightness before the next field fades
// down in turn. This is the "every non-header field gets a proper
// fade/slide transition, not a hard snap" treatment used everywhere data
// (not a fixed label/tag) is shown -- showText() is for header tags only.
void showFadeFrame(String text, int holdMs, int stepMs, int marqueeMs) {
  showFrame(text, holdMs, stepMs);  // first 8 columns
  marqueeRest(text, marqueeMs);
}


// Pads text to exactly 8 columns, split evenly on both sides (extra space
// goes right when the pad amount is odd). Used for short static header
// frames that should sit centered rather than crammed against the left.
String center8(const String &s) {
  int pad = 8 - (int)s.length();
  if (pad <= 0) return s.substring(0, 8);
  int left = pad / 2;
  String out;
  for (int i = 0; i < left; i++) out += ' ';
  out += s;
  while (out.length() < 8) out += ' ';
  return out;
}


// Centers a short tag (<= 7 chars, so there's room to move) and jiggles it a
// column left/right a few times before it settles, then holds -- the quake
// banner's "shake". Clamped to the 8 columns, so a 7-char tag like TSUNAMI
// just rocks between its two possible spots.
void shakeText(const String &s, int holdMs) {
  int pad  = 8 - (int)s.length();
  int home = pad / 2;  // same spot center8() would put it
  int lo = max(home - 1, 0), hi = min(home + 1, pad);
  for (int i = 0; i < 8; i++) {
    int off = (i % 2) ? hi : lo;
    writeRawFrame(String("        ").substring(0, off) + s, -1);
    delay(70);
  }
  g_frame = center8(s);
  writeRawFrame(g_frame, -1);
  delay(holdMs);
}

// Fade all the way down and back up to full, twice -- like NEWS, but it
// ends at full.
void pulse() {
  for (int i = 0; i < 2; i++) {
    fadeBrightnessBoth(0, 30);
    fadeBrightnessBoth(BRIGHT_FULL, 30);
  }
}

void blink(bool blinkOn) {

  if (blinkOn) {
    alpha4_0.blinkRate(HT16K33_BLINK_2HZ);
    alpha4_1.blinkRate(HT16K33_BLINK_2HZ);
  } else {
    alpha4_0.blinkRate(HT16K33_BLINK_OFF);
    alpha4_1.blinkRate(HT16K33_BLINK_OFF);
  }
}

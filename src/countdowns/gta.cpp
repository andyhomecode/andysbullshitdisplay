#include "countdowns/countdowns.h"

//   ____ _____  _    __     _____
//  / ___|_   _|/ \   \ \   / /_ _|
// | |  _  | | / _ \   \ \ / / | |
// | |_| | | |/ ___ \   \ V /  | |
//  \____| |_/_/   \_\   \_/  |___|
//
// Nate's countdown to GTA VI, from midnight local on release day. The
// countdown shows one cycle in GTA_ODDS, right after the retirement
// countdown; the day before and the day itself show every cycle. Nothing
// after that.
#define GTA_RELEASE_YEAR  2026
#define GTA_RELEASE_MONTH 11
#define GTA_RELEASE_DAY   19
#define GTA_ODDS 10

const String GTA_NATE = "  NATE  ", GTA_VI = " GTA VI ";  // centered

// NATE glitches in, shakes and takes an arrow.
static void gtaNate() {
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  glitchFlash(g_frame, GTA_NATE, true);
  g_frame = GTA_NATE;
  shakeText("NATE", 0);
  arrowHighlight(GTA_NATE, true);
  delay(700);
}

// GTA VI blinks a while, then glitches out.
static void gtaBlinkOut(int blinkMs) {
  blink(true);
  delay(blinkMs);
  blink(false);
  glitchFlash(g_frame, "        ", false);
  g_frame = "        ";
}

// NATE; GTA VI ripples in and pulses; "DAYS 23" lands and shakes, "+ 14 HRS"
// lands between arrows both ways, and GTA VI comes back to blink.
static void showGtaCountdown(long minLeft) {
  String days = "DAYS " + String(minLeft / 1440);
  String hrs  = center8("+ " + String(minLeft % 1440 / 60) + " HRS");

  gtaNate();
  rippleMorph(g_frame, GTA_VI);
  g_frame = GTA_VI;
  pulse();
  arrowHighlight(GTA_VI, false);
  delay(700);

  landRandomly(center8(days));
  shakeText(days, 0);
  arrowHighlight(g_frame, true);
  delay(1200);

  landRandomly(hrs);
  arrowHighlight(hrs, false);
  arrowHighlight(hrs, true);
  delay(1200);

  landRandomly(GTA_VI);
  gtaBlinkOut(2500);
}

// NATE; GTA VI shutters in and pulses; TOMORROW glitches in slowly, takes
// arrows both ways and blinks; GTA VI pulses again and blinks out.
static void showGtaTomorrow() {
  gtaNate();
  shutterMorph(g_frame, GTA_VI, true, 80);
  g_frame = GTA_VI;
  pulse();
  delay(500);

  glitchFlash(g_frame, "TOMORROW", true);
  g_frame = "TOMORROW";
  delay(500);
  arrowHighlight(g_frame, true);
  arrowHighlight(g_frame, false);
  arrowHighlight(g_frame, true);
  blink(true);
  delay(2000);
  blink(false);

  landRandomly(GTA_VI);
  pulse();
  gtaBlinkOut(2000);
}

// NATE; IT IS, FINALLY and HERE each land and shake; then GTA VI ripples in
// and pulses, and pulses, and pulses.
const char *const GTA_HERE_FRAMES[] = {"IT IS", "FINALLY", "HERE"};

static void showGtaLaunchDay() {
  gtaNate();
  for (const char *f : GTA_HERE_FRAMES) {
    landRandomly(center8(f));
    shakeText(f, 900);
  }
  rippleMorph(g_frame, GTA_VI, 120);
  g_frame = GTA_VI;
  for (int i = 0; i < 4; i++) pulse();
  arrowHighlight(GTA_VI, true);
  arrowHighlight(GTA_VI, false);
  for (int i = 0; i < 2; i++) pulse();
  gtaBlinkOut(3000);
}

// Picks by local calendar day. Needs a real clock.
static bool showGta(long nowEpoch) {
  if (nowEpoch < CLOCK_VALID) return false;
  time_t t = (time_t)nowEpoch;
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  long today = daysFromCivil(tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday);
  long release = daysFromCivil(GTA_RELEASE_YEAR, GTA_RELEASE_MONTH, GTA_RELEASE_DAY);
  if (today > release) return false;
  if (today == release)          showGtaLaunchDay();
  else if (today == release - 1) showGtaTomorrow();
  else if (random(GTA_ODDS) == 0)
    showGtaCountdown((release - today) * 1440L - tmNow.tm_hour * 60 - tmNow.tm_min);
  else return false;
  return true;
}

void demoGta() {
  showGtaCountdown(23 * 1440L + 14 * 60);  // "DAYS 23", "+ 14 HRS"
  showGtaTomorrow();
  showGtaLaunchDay();
}

const Feed gtaFeed = {"gta", showGta, [] { return settings.showGta; }, nullptr, 0};

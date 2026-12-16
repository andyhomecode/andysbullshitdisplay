#include "countdowns/countdowns.h"

//  _   _                __   __
// | \ | | _____      __ \ \ / /__  __ _ _ __
// |  \| |/ _ \ \ /\ / /  \ V / _ \/ _` | '__|
// | |\  |  __/\ V  V /    | |  __/ (_| | |
// |_| \_|\___| \_/\_/     |_|\___|\__,_|_|
//
// Every year, from the day after Christmas. From 8pm on the 31st it's the whole
// display: hours and minutes left, then a live count for the last three
// minutes, TEN NINE EIGHT, fireworks, and HAPPY NEW YEAR until 1am.
#define LAST_MINUTES 3  // the live count; matches PHASES

// The one coming up, or on Jan 1st the one that just did.
static int newYear() {
  time_t t = time(nullptr);
  struct tm now;
  localtime_r(&t, &now);
  return now.tm_year + 1900 + (now.tm_mon > 0);
}

static long minutesLeft(long now) { return localMinutes({newYear(), 1, 1, 0, 0}) - now; }

// A spark climbs column c, bursts outward and fizzles.
static void firework(int c) {
  uint16_t segs[8] = {0};
  const uint16_t CLIMB[] = {ALPHANUM_SEG_D, ALPHANUM_SEG_M, ALPHANUM_SEG_J};
  for (uint16_t spark : CLIMB) {
    segs[c] = spark;
    writeSegs(segs);
    delay(70);
  }
  for (int step = 0; step < 9; step++) {
    for (int i = 0; i < 8; i++) {
      int d = abs(i - c);
      float thin = step < 4 ? 1 : (9 - step) / 8.0f;
      segs[i] = d > step ? 0 : randomSegs((d == step ? 0.7f : 0.35f) * thin);
    }
    writeSegs(segs);
    delay(60);
  }
  g_frame = "        ";
  writeRawFrame(g_frame);
}

static void fireworks(int n) {
  fadeBrightnessBoth(BRIGHT_FULL, 4);
  for (int i = 0; i < n; i++) firework(random(8));
}

// NEW YEAR, "6 DAYS"; on the day itself, "13 HRS".
static void showDaysLeft(long now) {
  long left = minutesLeft(now);
  showHeader("NEW YEAR");
  if (left > 1440) showFrame(center8(String((left + 1439) / 1440) + " DAYS"), 2500);
  else             showFrame(center8(String(left / 60) + " HRS"), 2500);
}

const char *const EVE_BANNERS[] = {
  "SO LONG AND THANKS FOR ALL THE FISH", "NEW YEAR SAME BULLSHIT", "IS THE CHAMPAGNE COLD YET",
  "AULD LANG WHATEVER", "NOBODY KNOWS THE SECOND VERSE", "RESOLUTION: MORE SEGMENTS",
};

// The old year shakes and blows up; NEW YEAR, "3 HRS", "12 MIN"; a banner.
static void showEve(long now) {
  long left = minutesLeft(now);
  String oldYear = String(newYear() - 1);

  fadeBrightnessBoth(BRIGHT_FULL, 8);
  landRandomly(center8(oldYear));
  shakeText(oldYear, 500);
  glitchFlash(g_frame, "        ", true);
  fireworks(2);

  landRandomly("NEW YEAR");
  arrowHighlight(g_frame, true);
  delay(900);
  if (left >= 60) {
    landRandomly(center8(String(left / 60) + (left < 120 ? " HR" : " HRS")));
    delay(2000);
  }
  if (left % 60) {
    landRandomly(center8(String(left % 60) + " MIN"));
    delay(2000);
  }
  scrollAcross(EVE_BANNERS[random(sizeof(EVE_BANNERS) / sizeof(EVE_BANNERS[0]))]);
  g_frame = "        ";
}

static void showHappy() {
  String year = String(newYear());
  landRandomly(center8("HAPPY"));
  shakeText("HAPPY", 600);
  landRandomly("NEW YEAR");
  pulse();
  delay(900);
  landRandomly(center8(year));
  shakeText(year, 600);
  pulse();
}

// Counts the last minutes by the clock, "2-41" down to TEN NINE EIGHT, and
// stays for the big moment: no alerts in between, so nothing can talk over it.
static void showMidnight(long) {
  StayUp stayUp;
  const char *const WORDS[] = {"ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN"};

  long start = nowNyWallSec(time(nullptr));
  long left = 86400 - start % 86400;
  if (left > LAST_MINUTES * 60) left = 25;  // only a demo gets here early
  long midnight = start + left;

  fadeBrightnessBoth(BRIGHT_FULL, 8);
  landRandomly("NEW YEAR");
  for (long shown = -1; (left = midnight - nowNyWallSec(time(nullptr))) > 0; delay(10)) {
    if (left == shown) continue;
    shown = left;
    if (left <= 10) {
      setBrightnessBoth(BRIGHT_FULL);
      writeRawFrame(center8(WORDS[left - 1]));
      delay(300);
      fadeBrightnessBoth(BRIGHT_DIM, 30);
    } else if (left > 20 && left % 20 < 2) {
      writeRawFrame("NEW YEAR");  // what is it counting?
      delay(200);
    } else {
      char t[8];
      if (left >= 60) snprintf(t, sizeof(t), "%ld-%02ld", left / 60, left % 60);
      else            snprintf(t, sizeof(t), "%ld", left);
      writeRawFrame(center8(t));
      delay(200);
    }
  }
  fireworks(6);
  showHappy();
  fireworks(4);
}

static void showNewYearParty(long) {
  StayUp stayUp;
  String year = String(newYear()), banner = "HAPPY NEW YEAR " + year;
  const char *const frames[] = {"HAPPY", "NEW", "YEAR", year.c_str()};
  fireworks(4);
  showParty(frames, 4, banner.c_str());
}

static void showHungover(long) {
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  showHappy();
}

// In the order of the calendar, since it starts over every January.
static const Phase PHASES[] = {
  // until                    1 in  takeover
  {{EVERY_YEAR,  1,  1,  1,  0}, 1, true,  showNewYearParty},
  {{EVERY_YEAR,  1,  2,  0,  0}, 2, false, showHungover},
  {{EVERY_YEAR, 12, 26,  0,  0}, 1, false, nullptr},  // see you next year
  {{EVERY_YEAR, 12, 31,  0,  0}, 5, false, showDaysLeft},
  {{EVERY_YEAR, 12, 31, 20,  0}, 1, false, showDaysLeft},
  {{EVERY_YEAR, 12, 31, 23, 60 - LAST_MINUTES}, 1, true, showEve},
  {{EVERY_YEAR, 12, 31, 24,  0}, 1, true,  showMidnight},
};
const Countdown newYearCountdown = {"new year", &settings.showNewYear, PHASES, 7};

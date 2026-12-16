#include "countdowns/countdowns.h"

// this is a helper to do a cool display for the actual countdowns.
// Every transition in turn brings each of `frames` (up to 7 columns, so the
// last can shake) in over the one before, gives the last a shake, pulse or
// arrow, and takes it out to blank. Then the first slides in, `banner`
// scrolls through, the last blinks, and each fades up and out.
void showParty(const char *const frames[], int n, const char *banner) {
  String blank = "        ";
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  for (size_t i = 0; i < NUM_TRANSITIONS; i++) {
    for (int f = 0; f < n; f++) {
      String next = center8(frames[f]);
      TRANSITIONS[i].run(g_frame, next);
      g_frame = next;
      delay(800);
    }
    switch (i % 4) {
      case 0: shakeText(frames[n - 1], 0); break;
      case 1: pulse(); break;
      default: HIGHLIGHTS[i % 4 - 2].run(g_frame); break;
    }
    delay(800);
    TRANSITIONS[i].run(g_frame, blank);
    g_frame = blank;
  }
  showFrame(center8(frames[0]), 1500);
  scrollAcross(banner);
  showFrame(center8(frames[n - 1]), 0);
  blink(true);
  delay(3000);
  blink(false);
  for (int f = 0; f < n; f++) fadeInOut(center8(frames[f]), 1200);
}

// Lands `to` over whatever's showing through a random transition.
void landRandomly(const String &to) {
  TRANSITIONS[random(NUM_TRANSITIONS)].run(g_frame, to);
  g_frame = to;
}

// "3 HRS", then "12 MIN".
void landTimeLeft(long minutes) {
  if (minutes >= 60) {
    landRandomly(center8(String(minutes / 60) + (minutes < 120 ? " HR" : " HRS")));
    delay(2000);
  }
  if (minutes % 60) {
    landRandomly(center8(String(minutes % 60) + " MIN"));
    delay(2000);
  }
}

// Counts the last minutes by the clock, "2-41" down to TEN NINE EIGHT. It
// doesn't come back until midnight, so nothing can talk over the big moment.
void countToMidnight(const char *what) {
  const char *const WORDS[] = {"ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN"};

  long start = nowNyWallSec(time(nullptr));
  long left = 86400 - start % 86400;
  if (left > LAST_MINUTES * 60) left = 25;  // only a demo gets here early
  long midnight = start + left;

  String label = center8(what);
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  landRandomly(label);
  for (long shown = -1; (left = midnight - nowNyWallSec(time(nullptr))) > 0; delay(10)) {
    if (left == shown) continue;
    shown = left;
    if (left <= 10) {
      setBrightnessBoth(BRIGHT_FULL);
      writeRawFrame(center8(WORDS[left - 1]));
      delay(300);
      fadeBrightnessBoth(BRIGHT_DIM, 30);
    } else if (left > 20 && left % 20 < 2) {
      writeRawFrame(label);  // what is it counting?
      delay(200);
    } else {
      char t[8];
      if (left >= 60) snprintf(t, sizeof(t), "%ld-%02ld", left / 60, left % 60);
      else            snprintf(t, sizeof(t), "%ld", left);
      writeRawFrame(center8(t));
      delay(200);
    }
  }
}

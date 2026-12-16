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

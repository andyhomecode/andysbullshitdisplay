#include "display/loading_clock.h"
#include "display/display.h"
#include "display/transitions.h"
#include "util/time_utils.h"
#include <time.h>

static String g_progText = "        ";  // clock frame currently showing
static int    g_progPos  = 0;           // column the dot is on
static int    g_progDir  = 1;           // +1 right, -1 left
static bool   g_progRan  = false;       // clock already up this pass?

static String clockFrame() {
  long now = (long)time(nullptr);
  if (now < CLOCK_VALID) return "        ";
  time_t t = (time_t)now;
  struct tm tmLocal;
  localtime_r(&t, &tmLocal);
  char buf[8];
  snprintf(buf, sizeof(buf), "%02d-%02d", tmLocal.tm_hour, tmLocal.tm_min);
  return center8(buf);
}

void progReset() {
  g_progPos = 0;
  g_progDir = 1;
  g_progRan = false;
}

// First call of a pass fades down and scrambles whatever's showing into the
// clock; later ones scramble it again if the minute ticked.
void progBegin() {
  String now = clockFrame();
  if (!g_progRan) {
    g_progRan = true;
    fadeBrightnessBoth(BRIGHT_MIN, 8);
    noiseMorph(g_frame, now, g_progPos);
  } else if (now != g_progText) {
    noiseMorph(g_progText, now, g_progPos);
  }
  g_progText = now;
  g_frame    = now;
}

// `result` ('*' data | '0' none | 'X' error) isn't drawn -- each fetch logs
// its own outcome to Serial. Just steps the dot, bouncing off either end.
void progEnd(char result) {
  (void)result;
  if (g_progPos + g_progDir < 0 || g_progPos + g_progDir > 7) g_progDir = -g_progDir;
  g_progPos += g_progDir;
  writeRawFrame(g_progText, g_progPos);
}

// Scramble the clock out to blank; the next frame slides in over that.
void progFinish() {
  if (!g_progRan) return;
  noiseMorph(g_progText, "        ", -1);
  g_frame = "        ";
}

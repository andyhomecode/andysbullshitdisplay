#include "display/transitions.h"

// Each of the 14 segment bits set with probability `density` (0-1).
uint16_t randomSegs(float density) {
  uint16_t m = 0;
  for (int b = 0; b < 14; b++)
    if (random(1000) < (long)(density * 1000)) m |= (1 << b);
  return m;
}

// Segment static from one frame to another, across all 8 columns: the old
// glyph's segments drop out and the new one's lock in at random, with noise
// peaking halfway, then it settles exactly on `to`. The decimal point on
// dotCol (-1 = none) stays lit throughout. Scrambling out to blank, the
// static thins for another ~250ms down to a stray segment or two first.
void noiseMorph(const String &from, const String &to, int dotCol,
                int steps, int stepMs) {
  uint16_t a[8], b[8], segs[8];
  bool toBlank = true;
  for (int i = 0; i < 8; i++) {
    a[i] = glyphFor(i < (int)from.length() ? from.charAt(i) : ' ');
    b[i] = glyphFor(i < (int)to.length()   ? to.charAt(i)   : ' ');
    if (b[i]) toBlank = false;
  }
  for (int s = 1; s <= (toBlank ? steps - 1 : steps); s++) {
    float p = (float)s / steps;  // 0 -> 1: how far toward `to`
    for (int i = 0; i < 8; i++) {
      segs[i] = (a[i] & randomSegs(1 - p)) | (b[i] & randomSegs(p)) |
                randomSegs(p * (1 - p) * 1.4f) |
                ((p < 0.5f ? a[i] : b[i]) & ALPHANUM_SEG_DP);
      if (i == dotCol) segs[i] |= ALPHANUM_SEG_DP;
    }
    writeSegs(segs);
    delay(stepMs);
  }
  if (!toBlank) return;
  int tail = 250 / stepMs;
  float density = 0.12f, decay = powf(0.012f / density, 1.0f / tail);
  for (int s = 0; s < tail; s++) {
    density *= decay;
    for (int i = 0; i < 8; i++)
      segs[i] = randomSegs(density) | (i == dotCol ? ALPHANUM_SEG_DP : 0);
    writeSegs(segs);
    delay(stepMs);
  }
  for (int i = 0; i < 8; i++) segs[i] = (i == dotCol ? ALPHANUM_SEG_DP : 0);
  writeSegs(segs);
}

// The 14 segments (plus the decimal point) by where they sit in a column, for
// the transitions below that sweep a line across the glyphs. Rows run bottom
// to top, slices left to right.
const uint16_t SEG_ROWS[5] = {
  ALPHANUM_SEG_D | ALPHANUM_SEG_DP,
  ALPHANUM_SEG_E | ALPHANUM_SEG_N | ALPHANUM_SEG_M | ALPHANUM_SEG_L | ALPHANUM_SEG_C,
  ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2,
  ALPHANUM_SEG_F | ALPHANUM_SEG_H | ALPHANUM_SEG_J | ALPHANUM_SEG_K | ALPHANUM_SEG_B,
  ALPHANUM_SEG_A,
};
const uint16_t SEG_SLICES[5] = {
  ALPHANUM_SEG_F | ALPHANUM_SEG_E,
  ALPHANUM_SEG_H | ALPHANUM_SEG_N | ALPHANUM_SEG_G1,
  ALPHANUM_SEG_A | ALPHANUM_SEG_D | ALPHANUM_SEG_J | ALPHANUM_SEG_M,
  ALPHANUM_SEG_K | ALPHANUM_SEG_L | ALPHANUM_SEG_G2,
  ALPHANUM_SEG_B | ALPHANUM_SEG_C | ALPHANUM_SEG_DP,
};
#define SEG_ALL     0x7FFF
#define SEG_OUTLINE (ALPHANUM_SEG_A | ALPHANUM_SEG_B | ALPHANUM_SEG_C | \
                     ALPHANUM_SEG_D | ALPHANUM_SEG_E | ALPHANUM_SEG_F)

void glyphsOf(const String &s, uint16_t g[8]) {
  for (int i = 0; i < 8; i++) g[i] = glyphFor(i < (int)s.length() ? s.charAt(i) : ' ');
}

// A shutter rises over `from` a row at a time until every segment is lit,
// then rolls back down, uncovering `to` from the top. up=false drops it from
// the top bar instead and rolls it back up.
void shutterMorph(const String &from, const String &to, bool up, int stepMs) {
  uint16_t a[8], b[8], segs[8];
  glyphsOf(from, a);
  glyphsOf(to, b);
  for (int k = 1; k <= 10; k++) {
    int covered = k <= 5 ? k : 10 - k;
    uint16_t cover = 0;
    for (int r = 0; r < covered; r++) cover |= SEG_ROWS[up ? r : 4 - r];
    for (int i = 0; i < 8; i++) segs[i] = cover | ((k <= 5 ? a[i] : b[i]) & ~cover);
    writeSegs(segs);
    delay(k == 5 ? stepMs * 3 : stepMs);
  }
}

// Pistons: in each column a lit row rises from the bottom bar to the top,
// over `from` and with `to` coming up beneath it. Each column's piston starts
// at startStep[i] (in steps), so they ripple across. up=false drops them from
// the top bar instead.
void pistonMorph(const String &from, const String &to, const int startStep[8],
                 int stepMs, bool up) {
  uint16_t a[8], b[8], segs[8];
  glyphsOf(from, a);
  glyphsOf(to, b);
  int last = 0;
  for (int i = 0; i < 8; i++) last = max(last, startStep[i]);
  for (int s = 0; s <= last + 5; s++) {
    for (int i = 0; i < 8; i++) {
      int row = s - startStep[i];  // where this column's piston is
      if (row < 0)       segs[i] = a[i];
      else if (row >= 5) segs[i] = b[i];
      else {
        segs[i] = 0;
        for (int r = 0; r < 5; r++)
          segs[i] |= (r < row ? b[i] : r == row ? SEG_ALL : a[i]) & SEG_ROWS[up ? r : 4 - r];
      }
    }
    writeSegs(segs);
    delay(stepMs);
  }
}

// order: 0 left to right, 1 right to left, 2 random. One starts every 3
// steps, while the one before is still rising.
void pistons(const String &from, const String &to, int order) {
  int start[8];
  for (int i = 0; i < 8; i++) start[i] = 3 * (order == 1 ? 7 - i : i);
  if (order == 2) {
    for (int i = 7; i > 0; i--) {
      int j = random(i + 1), t = start[i];
      start[i] = start[j];
      start[j] = t;
    }
  }
  pistonMorph(from, to, start);
}

// One lit row sweeps up (or down) the whole display, `to` behind it and `from`
// still ahead: every piston at once.
void wipeVertical(const String &from, const String &to, bool up, int stepMs) {
  const int together[8] = {0};
  pistonMorph(from, to, together, stepMs, up);
}

// A bar two slices wide sweeps across, `to` behind it and `from` still ahead.
void wipeMorph(const String &from, const String &to, bool leftToRight, int stepMs) {
  uint16_t a[8], b[8], segs[8];
  glyphsOf(from, a);
  glyphsOf(to, b);
  const int n = 8 * 5;
  for (int e = 1; e <= n + 2; e++) {  // slices swept so far
    for (int i = 0; i < 8; i++) {
      segs[i] = 0;
      for (int sl = 0; sl < 5; sl++) {
        int p = i * 5 + sl;
        if (!leftToRight) p = n - 1 - p;
        segs[i] |= (p < e - 2 ? b[i] : p < e ? SEG_ALL : a[i]) & SEG_SLICES[sl];
      }
    }
    writeSegs(segs);
    delay(stepMs);
  }
}

// A solid sine hump four columns wide rolls across. Its front slope rises over
// `from`; the crest covers a full column, which is where the text changes, and
// the back slope falls away to uncover `to`.
#define WAVE_SLICES 20

void waveMorph(const String &from, const String &to, bool leftToRight, int stepMs) {
  uint16_t a[8], b[8], segs[8];
  glyphsOf(from, a);
  glyphsOf(to, b);
  const int n = 8 * 5;
  for (int e = 1; e < n + WAVE_SLICES; e++) {  // how far the front edge has got
    for (int i = 0; i < 8; i++) {
      segs[i] = 0;
      for (int sl = 0; sl < 5; sl++) {
        int p = i * 5 + sl;
        if (!leftToRight) p = n - 1 - p;
        float u = constrain((float)(e - p) / WAVE_SLICES, 0.0f, 1.0f);  // front to back
        float height = 5 * sinf(u * (float)M_PI);  // in rows
        uint16_t cover = 0;
        for (int r = 0; r < 5; r++)
          if (height > r + 0.5f) cover |= SEG_ROWS[r];
        segs[i] |= (cover | (u < 0.5f ? a[i] : b[i])) & SEG_SLICES[sl];
      }
    }
    writeSegs(segs);
    delay(stepMs);
  }
}

// An arrow shoots through `text` a column at a time along the middle bar,
// its shaft trailing over the three columns it just passed. It inverts what
// it crosses -- a lit segment goes dark under it -- so it shows over anything.
void arrowHighlight(const String &text, bool leftToRight, int stepMs) {
  uint16_t head = leftToRight ? (ALPHANUM_SEG_G1 | ALPHANUM_SEG_H | ALPHANUM_SEG_N)   // -> tip at center
                              : (ALPHANUM_SEG_G2 | ALPHANUM_SEG_K | ALPHANUM_SEG_L);  // <-
  uint16_t a[8], segs[8];
  glyphsOf(text, a);
  for (int h = 0; h <= 8 + 3; h++) {  // head's column, counted from where it enters
    for (int i = 0; i < 8; i++) {
      int c = leftToRight ? i : 7 - i;
      segs[i] = a[i];
      if (c == h) segs[i] ^= head;
      else if (c < h && c >= h - 3) segs[i] ^= ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2;
    }
    writeSegs(segs);
    delay(stepMs);
  }
}

// Every segment that differs between the two frames flips to `to`, one at a
// time in random order across the whole display, over about totalMs.
void segmentMorph(const String &from, const String &to, int totalMs) {
  uint16_t segs[8], b[8];
  glyphsOf(from, segs);
  glyphsOf(to, b);
  uint8_t diff[8 * 15];  // column * 15 + bit
  int n = 0;
  for (int i = 0; i < 8; i++)
    for (int bit = 0; bit < 15; bit++)
      if ((segs[i] ^ b[i]) & (1 << bit)) diff[n++] = i * 15 + bit;
  for (int k = n - 1; k > 0; k--) {
    int j = random(k + 1);
    uint8_t t = diff[k];
    diff[k] = diff[j];
    diff[j] = t;
  }
  int stepMs = n ? constrain(totalMs / n, 20, 80) : 0;
  for (int k = 0; k < n; k++) {
    segs[diff[k] / 15] ^= 1 << (diff[k] % 15);
    writeSegs(segs);
    delay(stepMs);
  }
}

// A flash ripples out from the middle two columns: each column lights fully,
// drops to its outline box, then lands on `to`.
void rippleMorph(const String &from, const String &to, int stepMs) {
  uint16_t a[8], b[8], segs[8];
  glyphsOf(from, a);
  glyphsOf(to, b);
  for (int t = 0; t <= 5; t++) {
    for (int i = 0; i < 8; i++) {
      int d = i < 4 ? 3 - i : i - 4;  // 0 for the middle pair
      segs[i] = d > t ? a[i] : d == t ? SEG_ALL : d == t - 1 ? SEG_OUTLINE : b[i];
    }
    writeSegs(segs);
    delay(stepMs);
  }
}

// A fresh random spread of lit segments every flash, like the board caught
// mid-scramble by a reset, flickers dimly over the display. speedUp: it
// flickers over `from` slowly, then faster and faster, and lands on `to` --
// starting up. Otherwise it flickers over `to`, fast then slower and slower
// -- winding down.
#define GLITCH_DENSITY 0.45f
#define GLITCH_BRIGHT  3
const int GLITCH_MS[] = {200, 100, 75, 50, 35, 25, 15, 10};
#define NUM_GLITCH_MS (sizeof(GLITCH_MS) / sizeof(GLITCH_MS[0]))

void glitchFlash(const String &from, const String &to, bool speedUp) {
  uint16_t base[8], segs[8];
  glyphsOf(speedUp ? from : to, base);
  uint8_t full = g_bright;
  for (size_t k = 0; k < NUM_GLITCH_MS; k++) {
    int ms = GLITCH_MS[speedUp ? k : NUM_GLITCH_MS - 1 - k];
    for (int i = 0; i < 8; i++) segs[i] = randomSegs(GLITCH_DENSITY);
    setBrightnessBoth(GLITCH_BRIGHT);
    writeSegs(segs);
    delay(ms);
    setBrightnessBoth(full);
    writeSegs(base);
    delay(ms);
  }
  glyphsOf(to, segs);
  writeSegs(segs);
}

// Every transition the random picks draw from. Add one here and it's in.
extern const Transition TRANSITIONS[] = {
  {"SCRAMBLE", [](const String &f, const String &t) { noiseMorph(f, t, -1); }},
  {"SHUT UP",  [](const String &f, const String &t) { shutterMorph(f, t, true); }},
  {"SHUT DN",  [](const String &f, const String &t) { shutterMorph(f, t, false); }},
  {"WIPE >",   [](const String &f, const String &t) { wipeMorph(f, t, true); }},
  {"WIPE <",   [](const String &f, const String &t) { wipeMorph(f, t, false); }},
  {"WAVE >",   [](const String &f, const String &t) { waveMorph(f, t, true); }},
  {"WAVE <",   [](const String &f, const String &t) { waveMorph(f, t, false); }},
  {"RIPPLE",   [](const String &f, const String &t) { rippleMorph(f, t); }},
  {"PISTON >", [](const String &f, const String &t) { pistons(f, t, 0); }},
  {"PISTON <", [](const String &f, const String &t) { pistons(f, t, 1); }},
  {"PISTON ?", [](const String &f, const String &t) { pistons(f, t, 2); }},
  {"MORPH",    [](const String &f, const String &t) { segmentMorph(f, t); }},
  {"GLITCH >", [](const String &f, const String &t) { glitchFlash(f, t, true); }},
  {"GLITCH <", [](const String &f, const String &t) { glitchFlash(f, t, false); }},
};
extern const size_t NUM_TRANSITIONS = sizeof(TRANSITIONS) / sizeof(TRANSITIONS[0]);

extern const Highlight HIGHLIGHTS[] = {
  {"ARROW >", [](const String &t) { arrowHighlight(t, true); }},
  {"ARROW <", [](const String &t) { arrowHighlight(t, false); }},
};
extern const size_t NUM_HIGHLIGHTS = sizeof(HIGHLIGHTS) / sizeof(HIGHLIGHTS[0]);

// A header lands on the display through a random one of the transitions
// above, at full brightness, and holds. One that fills all 8 columns, with no
// room to dress it up, gets a random highlight once it's there.
void showHeader(const String &text, int holdMs) {
  String next = text.substring(0, 8);
  while (next.length() < 8) next += " ";
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  TRANSITIONS[random(NUM_TRANSITIONS)].run(g_frame, next);
  g_frame = next;
  if (next[0] != ' ' && next[7] != ' ') {
    delay(300);
    HIGHLIGHTS[random(NUM_HIGHLIGHTS)].run(next);
  }
  delay(holdMs);
}

// Boot-time demo: each transition's name, then that transition into a sample
// header; then each highlight's name, cut to a full-width header, and that
// highlight over it. Turned on by DEMO_TRANSITIONS in config.h.
void demoTransitions() {
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  for (size_t i = 0; i < NUM_TRANSITIONS; i++) {
    String name = center8(TRANSITIONS[i].name);
    writeRawFrame(name, -1);
    delay(1200);
    TRANSITIONS[i].run(name, "Weather ");
    delay(1200);
  }
  for (size_t i = 0; i < NUM_HIGHLIGHTS; i++) {
    writeRawFrame(center8(HIGHLIGHTS[i].name), -1);
    delay(1200);
    writeRawFrame("ISS OVER", -1);
    delay(500);
    HIGHLIGHTS[i].run("ISS OVER");
    delay(1200);
  }
  g_frame = "ISS OVER";
}

// Like showFadeFrame(), but the first 8 columns scramble in through segment
// noise -- the loading clock's transition -- instead of sliding.
void showNoiseFrame(String text, int holdMs) {
  String first = text.substring(0, 8);
  while (first.length() < 8) first += " ";
  noiseMorph(g_frame, first, -1);
  g_frame = first;
  fadeBrightnessBoth(BRIGHT_FULL, 14);
  delay(holdMs);
  marqueeRest(text);
}

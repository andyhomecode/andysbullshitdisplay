#include "display/glyphs.h"

// Font lookup only -- never begun, so it never touches the bus. The library's
// ASCII font table is file-static, so borrow it through writeDigitAscii().
static Adafruit_AlphaNum4 g_fontLookup = Adafruit_AlphaNum4();

// The moon from up here in the northern hemisphere: it fills in from the right,
// then empties from the right. A hollow ring for new, so there's something to see.
#define MOON_LEFT   (ALPHANUM_SEG_E | ALPHANUM_SEG_F)
#define MOON_RIGHT  (ALPHANUM_SEG_B | ALPHANUM_SEG_C)
#define MOON_CAPS   (ALPHANUM_SEG_A | ALPHANUM_SEG_D)
#define MOON_MIDDLE (ALPHANUM_SEG_J | ALPHANUM_SEG_M)
#define MOON_INNER_LEFT  (ALPHANUM_SEG_H | ALPHANUM_SEG_G1 | ALPHANUM_SEG_L)
#define MOON_INNER_RIGHT (ALPHANUM_SEG_K | ALPHANUM_SEG_G2 | ALPHANUM_SEG_N)
#define MOON_FULL   (MOON_LEFT | MOON_RIGHT | MOON_CAPS | MOON_MIDDLE | MOON_INNER_LEFT | MOON_INNER_RIGHT)
static const uint16_t MOONS[8] = {
  MOON_LEFT | MOON_RIGHT | MOON_CAPS,           // new
  MOON_RIGHT | MOON_CAPS,                       // ]
  MOON_RIGHT | MOON_INNER_RIGHT | MOON_MIDDLE,  // first quarter
  MOON_FULL & ~MOON_LEFT,
  MOON_FULL,
  MOON_FULL & ~MOON_RIGHT,
  MOON_LEFT | MOON_INNER_LEFT | MOON_MIDDLE,    // last quarter
  MOON_LEFT | MOON_CAPS,                        // [
};

// 14-segment bitmask for one character, including the direction-arrow glyphs.
uint16_t glyphFor(char c) {
  if (c & CHAR_DP) return glyphFor(c & ~CHAR_DP) | ALPHANUM_SEG_DP;
  if (c == GLYPH_DOWN_CH) return GLYPH_DOWN;
  if (c == GLYPH_UP_CH)   return GLYPH_UP;
  if (c == GLYPH_TOP_CH)  return GLYPH_TOP;
  if (c == GLYPH_WHEEL_CH) return glyphFor('o') | GLYPH_TOP;
  if (c == GLYPH_BIKE_REAR_CH)  return glyphFor('o') | GLYPH_BIKE_REAR;
  if (c == GLYPH_BIKE_FRAME_CH) return GLYPH_BIKE_FRAME;
  if (c == GLYPH_BIKE_FRONT_CH) return glyphFor('o') | GLYPH_BIKE_FRONT;
  if (c == GLYPH_DOORS_CH)      return GLYPH_DOORS;
  if (c >= GLYPH_MOON_CH && c < GLYPH_MOON_CH + 8) return MOONS[c - GLYPH_MOON_CH];
  g_fontLookup.writeDigitAscii(0, c);
  return g_fontLookup.displaybuffer[0];
}

// Moves each '.' onto the column of the character before it, so "N.P. WELL"
// takes 7 columns instead of 9.
String foldDots(const String &s) {
  String out;
  for (unsigned int i = 0; i < s.length(); i++) {
    int last = (int)out.length() - 1;
    if (s[i] == '.' && last >= 0 && !(out[last] & CHAR_DP)) out.setCharAt(last, out[last] | CHAR_DP);
    else out += s[i];
  }
  return out;
}

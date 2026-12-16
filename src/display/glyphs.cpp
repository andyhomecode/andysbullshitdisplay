#include "display/glyphs.h"

// Font lookup only -- never begun, so it never touches the bus. The library's
// ASCII font table is file-static, so borrow it through writeDigitAscii().
static Adafruit_AlphaNum4 g_fontLookup = Adafruit_AlphaNum4();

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

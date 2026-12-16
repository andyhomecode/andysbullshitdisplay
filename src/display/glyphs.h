#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>

// Custom 14-segment glyphs, carried through the string/scroll pipeline as
// sentinel bytes: wherever one lands in a frame, writeRawFrame() renders it
// raw instead of as ASCII.
//   downtown -- a down arrowhead "\|/" in the top half   (H + J + K)
//   uptown   -- an up arrowhead   "/|\" in the bottom half (N + M + L)
//   top bar  -- the crest of the tide banner's wave, over '-' and '_'; the bus roof
//   wheel    -- the bus roof over a small 'o'
//   bike     -- three columns: a wheel with a stay rising to the seat, the frame
//               (top tube over a Y down to the pedals), a wheel under the fork
//   doors    -- a train car's set of doors: a closed frame split down the middle
//   moon     -- eight of them, new to waning crescent: GLYPH_MOON_CH + 0 to 7
#define GLYPH_DOWN   (ALPHANUM_SEG_H | ALPHANUM_SEG_J | ALPHANUM_SEG_K)
#define GLYPH_UP     (ALPHANUM_SEG_N | ALPHANUM_SEG_M | ALPHANUM_SEG_L)
#define GLYPH_TOP    ALPHANUM_SEG_A
#define GLYPH_DOWN_CH '\x01'
#define GLYPH_UP_CH   '\x02'
#define GLYPH_TOP_CH  '\x03'
#define GLYPH_WHEEL_CH '\x04'
#define GLYPH_BIKE_REAR  (ALPHANUM_SEG_K)
#define GLYPH_BIKE_FRAME (ALPHANUM_SEG_A | ALPHANUM_SEG_H | ALPHANUM_SEG_K | ALPHANUM_SEG_M)
#define GLYPH_BIKE_FRONT (ALPHANUM_SEG_H)
#define GLYPH_BIKE_REAR_CH  '\x05'
#define GLYPH_BIKE_FRAME_CH '\x06'
#define GLYPH_BIKE_FRONT_CH '\x07'
#define BIKE "\x05\x06\x07"
#define GLYPH_DOORS (ALPHANUM_SEG_A | ALPHANUM_SEG_B | ALPHANUM_SEG_C | ALPHANUM_SEG_D | \
                     ALPHANUM_SEG_E | ALPHANUM_SEG_F | ALPHANUM_SEG_J | ALPHANUM_SEG_M)
#define GLYPH_DOORS_CH '\x08'
#define GLYPH_MOON_CH  '\x0e'  // to \x15

// Set on a character to light its column's decimal point too -- see foldDots().
#define CHAR_DP 0x80

// 14-segment bitmask for one character, including the direction-arrow glyphs.
uint16_t glyphFor(char c);

// Moves each '.' onto the column of the character before it, so "N.P. WELL"
// takes 7 columns instead of 9.
String foldDots(const String &s);

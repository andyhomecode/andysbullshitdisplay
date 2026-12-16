#pragma once
// Four fake columns of LEDs. host.cpp watches the pair of them.
#include <Arduino.h>

#define ALPHANUM_SEG_A 0x0001
#define ALPHANUM_SEG_B 0x0002
#define ALPHANUM_SEG_C 0x0004
#define ALPHANUM_SEG_D 0x0008
#define ALPHANUM_SEG_E 0x0010
#define ALPHANUM_SEG_F 0x0020
#define ALPHANUM_SEG_G1 0x0040
#define ALPHANUM_SEG_G2 0x0080
#define ALPHANUM_SEG_H 0x0100
#define ALPHANUM_SEG_J 0x0200
#define ALPHANUM_SEG_K 0x0400
#define ALPHANUM_SEG_L 0x0800
#define ALPHANUM_SEG_M 0x1000
#define ALPHANUM_SEG_N 0x2000
#define ALPHANUM_SEG_DP 0x4000

#define HT16K33_BLINK_OFF 0
#define HT16K33_BLINK_2HZ 1
#define HT16K33_BLINK_1HZ 2
#define HT16K33_BLINK_HALFHZ 3

class Adafruit_AlphaNum4 {
 public:
  bool begin(uint8_t addr) { address = addr; return true; }
  void clear() { memset(displaybuffer, 0, sizeof(displaybuffer)); }
  void setBrightness(uint8_t b);
  void blinkRate(uint8_t rate);
  void writeDisplay();
  void writeDigitRaw(uint8_t col, uint16_t segs) { displaybuffer[col] = segs; }
  void writeDigitAscii(uint8_t col, uint8_t c, bool dot = false);

  uint16_t displaybuffer[8] = {0};

 private:
  uint8_t address = 0;
};

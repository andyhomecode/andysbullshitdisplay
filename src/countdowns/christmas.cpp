#include "countdowns/countdowns.h"

//   ____ _          _     _
//  / ___| |__  _ __(_)___| |_ _ __ ___   __ _ ___
// | |   | '_ \| '__| / __| __| '_ ` _ \ / _` / __|
// | |___| | | | |  | \__ \ |_| | | | | | (_| \__ \ .
//  \____|_| |_|_|  |_|___/\__|_| |_| |_|\__,_|___/
//
// Every year, from December 1st. On Christmas Eve it keeps tabs on Santa, and
// from 8pm it's the whole display: hours and minutes left, then a live count
// to midnight. Then it's a party all Christmas Day, dimmed overnight like
// everything else, once the first hour's over.

static long minutesLeft(long now) { return phaseEnd({{EVERY_YEAR, 12, 25, 0, 0}, 1, false, nullptr}, now) - now; }

// --- Things to look at -------------------------------------------------------------

// Text with a string of lights along the bottom: the decimal points.
static void twinkle(const String &text, int holdMs) {
  uint16_t base[8], segs[8];
  glyphsOf(text, base);
  for (int t = 0; t < holdMs; t += 160) {
    for (int i = 0; i < 8; i++) segs[i] = base[i] | (random(2) ? ALPHANUM_SEG_DP : 0);
    writeSegs(segs);
    delay(160);
  }
  g_frame = text;
  writeRawFrame(text);
}

// Snow falls past text, and settles along the bottom.
static void snow(const String &text, int ms) {
  const uint16_t FALL[] = {ALPHANUM_SEG_A, ALPHANUM_SEG_H | ALPHANUM_SEG_K, ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2,
                           ALPHANUM_SEG_L | ALPHANUM_SEG_N, ALPHANUM_SEG_D};
  uint16_t base[8], segs[8];
  int flake[8];  // how far down each column's is; -1 = none
  glyphsOf(text, base);
  for (int &f : flake) f = -1;
  for (int t = 0; t < ms; t += 110) {
    for (int i = 0; i < 8; i++) {
      if (flake[i] >= 0) flake[i]++;
      else if (random(6) == 0) flake[i] = 0;
      if (flake[i] > 4) {
        flake[i] = -1;
        base[i] |= ALPHANUM_SEG_D;
      }
      segs[i] = base[i] | (flake[i] >= 0 ? FALL[flake[i]] : 0);
    }
    writeSegs(segs);
    delay(110);
  }
  g_frame = text;
}

// Three reindeer at a gallop and a fat man in a sleigh, right to left.
static void sleigh() {
  const uint16_t HEAD  = ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2 | ALPHANUM_SEG_H | ALPHANUM_SEG_J;
  const uint16_t BACK  = ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2;
  const uint16_t LEGS[] = {ALPHANUM_SEG_E | ALPHANUM_SEG_C, ALPHANUM_SEG_L | ALPHANUM_SEG_N};
  const uint16_t FRONT = ALPHANUM_SEG_F | ALPHANUM_SEG_E | ALPHANUM_SEG_D;
  const uint16_t SANTA = ALPHANUM_SEG_A | ALPHANUM_SEG_H | ALPHANUM_SEG_K | ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2 | ALPHANUM_SEG_D;
  const uint16_t SACK  = ALPHANUM_SEG_G1 | ALPHANUM_SEG_G2 | ALPHANUM_SEG_B | ALPHANUM_SEG_C | ALPHANUM_SEG_D;
  const uint16_t TEAM[] = {HEAD, BACK, 0, HEAD, BACK, 0, HEAD, BACK, BACK, FRONT, SANTA, SACK};
  const int N = sizeof(TEAM) / sizeof(TEAM[0]);

  uint16_t segs[8];
  fadeBrightnessBoth(BRIGHT_FULL, 4);
  for (int at = 8; at >= -N; at--) {
    for (int i = 0; i < 8; i++) {
      int c = i - at;
      segs[i] = c < 0 || c >= N ? 0 : TEAM[c];
      if (c >= 0 && c < 8 && c % 3 == 1) segs[i] |= LEGS[(at + c) & 1];
    }
    writeSegs(segs);
    delay(150);
  }
  g_frame = "        ";
}

// One or the other, to finish on.
static void sleighOrSnow(const String &text) {
  if (random(2)) return sleigh();
  if (g_frame != text) landRandomly(text);
  snow(text, 3500);
}

// --- Where's Santa? ----------------------------------------------------------------
// He works midnights, so he's wherever it last struck twelve: start at UTC+14
// and go west an hour at a time.
const char *const SANTA_AT[] = {  // UTC+14 down to UTC-11, on winter time
  "KIRIBATI", "NEW ZEALAND", "FIJI", "AUSTRALIA", "GUAM", "JAPAN", "CHINA", "VIETNAM",
  "BANGLADESH", "PAKISTAN", "DUBAI", "MADAGASCAR", "FINLAND", "FRANCE", "ENGLAND",
  "THE AZORES", "GREENLAND", "BRAZIL", "PUERTO RICO", "NEW YORK", "CHICAGO", "DENVER",
  "CALIFORNIA", "ALASKA", "HAWAII", "SAMOA",
};

static String santaAt(long now) {
  long epoch = time(nullptr);
  long utcOffset = (nowNyWallSec(epoch) - epoch) / 60;
  long flying = 14 * 60 - utcOffset - minutesLeft(now);  // minutes since midnight at UTC+14
  if (flying < 0) return "AT THE NORTH POLE";
  size_t zone = flying / 60, last = sizeof(SANTA_AT) / sizeof(SANTA_AT[0]) - 1;
  return String("OVER ") + SANTA_AT[zone < last ? zone : last];
}

// SANTA IS, "OVER GREENLAND".
static void showSanta(long now) {
  showFrame(center8("SANTA IS"), 900);
  showFadeFrame(santaAt(now), 2000);
}

// --- The phases ----------------------------------------------------------------------

// XMAS IN, "9 DAYS", and the sleigh or some snow.
static void showDaysLeft(long now) {
  showHeader(center8("XMAS IN"));
  String days = center8(String((minutesLeft(now) + 1439) / 1440) + " DAYS");
  showFrame(days, 2000);
  twinkle(days, 1500);
  sleighOrSnow(days);
}

// XMAS EVE, "13 HRS", Santa, and the sleigh or some snow.
static void showEveDay(long now) {
  showHeader("XMAS EVE");
  showFrame(center8(String(minutesLeft(now) / 60) + " HRS"), 2500);
  showSanta(now);
  sleighOrSnow("XMAS EVE");
}

const char *const EVE_BANNERS[] = {
  "NOT A CREATURE WAS STIRRING", "HE SEES YOU WHEN YOU'RE SLEEPING WHICH IS WEIRD",
  "BATTERIES NOT INCLUDED", "IT'S A MAJOR AWARD", "DIE HARD IS A CHRISTMAS MOVIE",
  "YOU'LL SHOOT YOUR EYE OUT",
};

// The sleigh, XMAS IN, "3 HRS", "12 MIN", Santa, and a banner, in the snow.
static void showEveNight(long now) {
  sleigh();
  landRandomly("XMAS EVE");
  snow(g_frame, 2500);
  landTimeLeft(minutesLeft(now));
  showSanta(now);
  scrollAcross(EVE_BANNERS[random(sizeof(EVE_BANNERS) / sizeof(EVE_BANNERS[0]))]);
  g_frame = "        ";
}

static void showMerry() {
  fadeBrightnessBoth(BRIGHT_FULL, 8);
  landRandomly(center8("MERRY"));
  twinkle(g_frame, 1500);
  landRandomly(center8("XMAS"));
  twinkle(g_frame, 2500);
}

static void showMidnight(long) {
  StayUp stayUp;
  countToMidnight("XMAS IN");
  sleigh();
  showMerry();
  snow(g_frame, 4000);
}

static void showChristmasParty(long) {
  const char *const FRAMES[] = {"MERRY", "XMAS"};
  snow("        ", 4000);
  showMerry();
  sleigh();
  showParty(FRAMES, 2, "MERRY CHRISTMAS YA FILTHY ANIMAL");
}

static void showLateParty(long now) {
  StayUp stayUp;
  showChristmasParty(now);
}

static const Phase PHASES[] = {
  // until                    1 in  takeover
  {{EVERY_YEAR, 12,  1,  0,  0}, 1, false, nullptr},
  {{EVERY_YEAR, 12, 24,  0,  0}, 2, false, showDaysLeft},
  {{EVERY_YEAR, 12, 24, 20,  0}, 1, false, showEveDay},
  {{EVERY_YEAR, 12, 24, 23, 60 - LAST_MINUTES}, 1, true, showEveNight},
  {{EVERY_YEAR, 12, 25,  0,  0}, 1, true,  showMidnight},
  {{EVERY_YEAR, 12, 25,  1,  0}, 1, true,  showLateParty},
  {{EVERY_YEAR, 12, 26,  0,  0}, 1, true,  showChristmasParty},
};
const Countdown christmasCountdown = {"christmas", &settings.showChristmas, PHASES, 7};

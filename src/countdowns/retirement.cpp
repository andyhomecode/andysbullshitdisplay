#include "countdowns/countdowns.h"

//  ____       _   _                          _
// |  _ \ ___| |_(_)_ __ ___ _ __ ___   ___ _ __ | |_
// | |_) / _ \ __| | '__/ _ \ '_ ` _ \ / _ \ '_ \| __|
// |  _ <  __/ |_| | | |  __/ | | | | |  __/ | | | |_
// |_| \_\___|\__|_|_|  \___|_| |_| |_|\___|_| |_|\__|
//
// Michele's last shifts at MyEyeDoctor (2026). A shift stops counting at 3pm
// on its day. From 3pm on the second-to-last one it's a party, and the party
// is the whole display: ONE MORE DAY, then RETIRED once the last one's done,
// until 12:01am Thanksgiving morning. After that, RETIRED! for the rest of the
// year.
#define RETIRE_YEAR            2026
#define RETIRE_SHIFT_DONE_HOUR 15
const uint8_t RETIRE_WORK_DAYS[][2] = {  // {month, day}
  {10, 6}, {10, 8}, {10, 9}, {10, 16}, {10, 20}, {10, 22}, {10, 23}, {10, 24},
  {10, 27}, {10, 29}, {10, 30}, {11, 3}, {11, 5}, {11, 6}, {11, 7}, {11, 10},
  {11, 19}, {11, 20}, {11, 21}, {11, 24},  // the last two are in PHASES too
};

const char *const RETIRE_BANNERS[] = {
  "DAYS UNTIL RETIREMENT", "MICHELE COUNTDOWN CLOCK", "DAYS TILL FREEDOM",
  "DAYS REMAINING", "FUCK ALL YALL", "I WANT YOU TO HAVE THIS STAPLER",
  "WE DO WHAT WE WANT", "WALKS TO INFRASTRUCTURE", "NO MORE WORK", "PEACE OUT",
};

static int retireShiftsLeft(long now) {
  int left = 0;
  for (const uint8_t (&day)[2] : RETIRE_WORK_DAYS) {
    if (now < localMinutes({RETIRE_YEAR, day[0], day[1], RETIRE_SHIFT_DONE_HOUR, 0})) left++;
  }
  return left;
}

// RETIRED scrambles in, shakes like the quake tag and pulses like NEWS; WORK
// (shifts left, today's until 3pm) pushes it out as "18 DAYS", a random banner
// rides through, then the days and RETIRED push back in and RETIRED pulses
// again and scrambles away.
static void showShiftsLeft(long now) {
  String retired = center8("RETIRED");
  String days = center8(String(retireShiftsLeft(now)) + " DAYS");

  fadeBrightnessBoth(BRIGHT_FULL, 8);
  noiseMorph(g_frame, retired, -1, 24, 40);
  g_frame = retired;
  shakeText("RETIRED", 0);
  pulse();
  showFrame(days, 1500);
  scrollAcross(RETIRE_BANNERS[random(sizeof(RETIRE_BANNERS) / sizeof(RETIRE_BANNERS[0]))]);
  showFrame(days, 1500);
  showFrame(retired, 0);
  pulse();
  g_frame = "        ";
  noiseMorph(retired, g_frame, -1, 24, 40);
}

const char *const ONE_MORE_DAY_FRAMES[] = {"ONE", "MORE", "DAY"};
const char *const RETIRED_FRAMES[] = {"RETIRED"};

static void showOneMoreDay(long) { showParty(ONE_MORE_DAY_FRAMES, 3, "ONE MORE DAY  ONE MORE DAY"); }
static void showRetired(long)    { showParty(RETIRED_FRAMES, 1, "RETIRED RETIRED RETIRED"); }
static void showAfterglow(long)  { fadeInOut("RETIRED!", 2000); }

static const Phase PHASES[] = {
  {{2026, 11, 21, 15, 0}, 1, false, showShiftsLeft},
  {{2026, 11, 24, 15, 0}, 1, true,  showOneMoreDay},
  {{2026, 11, 26,  0, 1}, 1, true,  showRetired},
  {{2027,  1,  1,  0, 0}, 1, false, showAfterglow},
};
const Countdown retirementCountdown = {"retirement", &settings.showRetirement, PHASES, 4};

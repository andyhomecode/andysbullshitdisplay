#include "countdowns/countdowns.h"

//  ____       _   _                          _
// |  _ \ ___| |_(_)_ __ ___ _ __ ___   ___ _ __ | |_
// | |_) / _ \ __| | '__/ _ \ '_ ` _ \ / _ \ '_ \| __|
// |  _ <  __/ |_| | | |  __/ | | | | |  __/ | | | |_
// |_| \_\___|\__|_|_|  \___|_| |_| |_|\___|_| |_|\__|
//
// Michele's last shifts at MyEyeDoctor (2026). A shift stops counting at
// RETIRE_SHIFT_DONE_HOUR on its day; retirement starts when the last one does.
const uint8_t RETIRE_WORK_DAYS[][2] = {  // {month, day}
  {10, 6}, {10, 8}, {10, 9}, {10, 16}, {10, 20}, {10, 22}, {10, 23}, {10, 24},
  {10, 27}, {10, 29}, {10, 30}, {11, 3}, {11, 5}, {11, 6}, {11, 7}, {11, 10},
  {11, 19}, {11, 20}, {11, 21}, {11, 24},
};
#define RETIRE_YEAR 2026
#define RETIRE_SHIFT_DONE_HOUR 15  // 3pm local
// Party modes take over the whole display: ONE MORE DAY from the
// second-to-last shift's 3pm, RETIRED from the last one's, until 12:01am
// Thanksgiving morning.
#define RETIRE_PARTY_END_MONTH 11
#define RETIRE_PARTY_END_DAY   26
#define RETIRE_PARTY_END_MIN   1   // minutes past midnight
#define NUM_RETIRE_WORK_DAYS (sizeof(RETIRE_WORK_DAYS) / sizeof(RETIRE_WORK_DAYS[0]))

const char *const RETIRE_BANNERS[] = {
  "DAYS UNTIL RETIREMENT", "MICHELE COUNTDOWN CLOCK", "DAYS TILL FREEDOM",
  "DAYS REMAINING", "FUCK ALL YALL", "I WANT YOU TO HAVE THIS STAPLER",
  "WE DO WHAT WE WANT", "WALKS TO INFRASTRUCTURE", "NO MORE WORK", "PEACE OUT",
};

static int retireShiftsLeft(const struct tm &tmNow) {
  long today = daysFromCivil(tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday);
  int work = 0;
  for (size_t i = 0; i < NUM_RETIRE_WORK_DAYS; i++) {
    long shift = daysFromCivil(RETIRE_YEAR, RETIRE_WORK_DAYS[i][0], RETIRE_WORK_DAYS[i][1]);
    if (shift > today || (shift == today && tmNow.tm_hour < RETIRE_SHIFT_DONE_HOUR)) work++;
  }
  return work;
}

enum RetirePartyMode { PARTY_NONE, PARTY_ONE_MORE_DAY, PARTY_RETIRED };

// Needs NTP: without a real clock it's never party time.
static RetirePartyMode retirementParty(long nowEpoch) {
  if (nowEpoch < CLOCK_VALID) return PARTY_NONE;
  time_t t = (time_t)nowEpoch;
  struct tm tmNow;
  localtime_r(&t, &tmNow);
  long nowMin = daysFromCivil(tmNow.tm_year + 1900, tmNow.tm_mon + 1, tmNow.tm_mday) * 1440L +
                tmNow.tm_hour * 60 + tmNow.tm_min;
  long endMin = daysFromCivil(RETIRE_YEAR, RETIRE_PARTY_END_MONTH, RETIRE_PARTY_END_DAY) * 1440L +
                RETIRE_PARTY_END_MIN;
  if (nowMin >= endMin) return PARTY_NONE;
  switch (retireShiftsLeft(tmNow)) {
    case 1:  return PARTY_ONE_MORE_DAY;
    case 0:  return PARTY_RETIRED;
    default: return PARTY_NONE;
  }
}

const char *const ONE_MORE_DAY_FRAMES[] = {"ONE", "MORE", "DAY"};
const char *const RETIRED_FRAMES[] = {"RETIRED"};

static void showRetirementParty(RetirePartyMode mode) {
  if (mode == PARTY_ONE_MORE_DAY) showParty(ONE_MORE_DAY_FRAMES, 3, "ONE MORE DAY  ONE MORE DAY");
  else showParty(RETIRED_FRAMES, 1, "RETIRED RETIRED RETIRED");
}

// RETIRED scrambles in, shakes like the quake tag and pulses like NEWS; WORK
// (shifts left, today's until 3pm) pushes it out as "18 DAYS", a random banner
// rides through, then the days and RETIRED push back in and RETIRED pulses
// again and scrambles away.
// Down to the last shift, just a blinking ONE MORE DAY; after it, RETIRED!
// for the rest of the year. (The party modes cover both until Thanksgiving.)
static bool showRetirement(long nowEpoch) {
  time_t t = (time_t)nowEpoch;
  struct tm tmNow;
  localtime_r(&t, &tmNow);

  int work = retireShiftsLeft(tmNow);
  if (work == 0) {
    if (tmNow.tm_year + 1900 != RETIRE_YEAR) return false;
    fadeInOut("RETIRED!", 2000);
    return true;
  }
  if (work == 1) {
    blink(true);
    scrollAcross("ONE MORE DAY");
    blink(false);
    return true;
  }
  String retired = center8("RETIRED");
  String days = center8(String(work) + " DAYS");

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
  return true;
}

bool showRetirementTakeover() {
  if (!settings.showRetirement) return false;
  RetirePartyMode party = retirementParty((long)time(nullptr));
  if (party == PARTY_NONE) return false;
  showRetirementParty(party);
  return true;
}

void demoRetirement() {
  showRetirementParty(PARTY_ONE_MORE_DAY);
  showRetirementParty(PARTY_RETIRED);
}

const Feed retirementFeed = {"retirement", showRetirement, [] { return settings.showRetirement; }, nullptr, 0};

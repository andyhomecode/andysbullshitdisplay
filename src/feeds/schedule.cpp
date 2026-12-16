#include "feeds/schedule.h"
#include "countdowns/countdowns.h"
#include "feeds/feed.h"

#define COUNT(a) (sizeof(a) / sizeof(a[0]))

// These go first, in this order, while they last. How often each shows, and
// whether it takes over the display, is up to the phase it's in.
static const Countdown *const COUNTDOWNS[] = {
  &retirementCountdown,
  &gtaCountdown,
  &christmasCountdown,
  &newYearCountdown,
};

// Urgent: shown every cycle, in this order, whenever they have something --
// even when a countdown has taken over the display. They always fetch, each on
// its own clock.
static const Feed *const ALERTS[] = {
  &ntfyUrgentFeed,
  &nwsAlertFeed,
  &oemAlertFeed,
  &quakeFeed,
  &squawkFeed,
  &auroraFeed,
};

// Shown every cycle too, after the alerts, but not during a takeover.
static const Feed *const ALWAYS[] = {
  &ntfyFeed,
  &planeFeed,
  &sonosFeed,
};

// Everything else. Each cycle picks settings.feedsPerCycle of these up front
// and runs only their fetches, so a pass never waits on an API call for a feed
// it isn't about to show.
//
// `weight` is each feed's odds of being picked, relative to the others -- the
// knob to turn when something shows up too often or not enough (0 = never).
// A feed whose has() says no once it's fetched (ISS, the hurricane, airport
// delays, high UV and the like are usually empty) is passed over for another.
struct WeightedFeed {
  int         weight;
  const Feed *feed;
};
static const WeightedFeed RANDOM_FEEDS[] = {
  { 8, &trainsFeed },
  { 6, &busesFeed },
  { 4, &citibikeFeed },
  { 6, &wxNowFeed },
  { 5, &forecastFeed },
  { 2, &airFeed },
  { 2, &uvFeed },
  { 6, &airportsFeed },
  { 6, &sportsFeed },
  { 3, &newsFeed },
  { 4, &stocksFeed },
  { 3, &yenFeed },
  { 1, &bitcoinFeed },
  { 3, &tokyoFeed },
  { 2, &jpHolidayFeed },
  { 2, &holidayFeed },
  { 3, &sunFeed },
  { 2, &daylightFeed },
  { 1, &solsticesFeed },
  { 3, &moonFeed },
  { 3, &tideFeed },
  { 2, &waterFeed },
  { 2, &microSeasonsFeed },
  { 2, &voyagerFeed },
  { 2, &dsnFeed },
  { 1, &fireballFeed },
  { 3, &complaints311Feed },
  { 2, &wikipediaFeed },
  { 1, &volcanoFeed },
  { 1, &debtFeed },
  { 2, &riverFeed },
  { 2, &powerFeed },
  { 1, &southPoleFeed },
  { 2, &wellFeed },
  { 6, &issFeed },
  { 5, &hurricaneFeed },
  { 3, &launchFeed },
  { 2, &asteroidFeed },
  { 1, &icebergFeed },
  { 1, &co2Feed },
  { 1, &wordFeed },
  { 2, &horoscopeFeed },
  { 1, &magic8Feed },
  { 2, &mathQuizFeed },
  { 2, &philosophyFeed },
  { 1, &deepThoughtsFeed },
};

static bool hasData(const Feed &f) { return !f.has || f.has(); }

// Draws feeds at random, weighted and without repeats, fetching each candidate
// if it's due, until settings.feedsPerCycle of them have data. Fills `out` and
// returns how many it found.
static int pickFeeds(const Feed *out[COUNT(RANDOM_FEEDS)]) {
  static RefetchTimer timers[COUNT(RANDOM_FEEDS)];
  bool tried[COUNT(RANDOM_FEEDS)] = {false};
  int picked = 0;
  while (picked < settings.feedsPerCycle) {
    long total = 0;
    for (size_t i = 0; i < COUNT(RANDOM_FEEDS); i++) if (!tried[i]) total += RANDOM_FEEDS[i].weight;
    if (total <= 0) break;  // ran out of candidates

    long r = random(total);
    size_t i = 0;
    for (;; i++) {
      if (tried[i]) continue;
      if (r < RANDOM_FEEDS[i].weight) break;
      r -= RANDOM_FEEDS[i].weight;
    }
    tried[i] = true;

    const Feed &f = *RANDOM_FEEDS[i].feed;
    if (f.fetch && timers[i].due(f.refetchMs)) f.fetch();
    if (hasData(f)) {
      out[picked++] = &f;
      Serial.printf("pick: %s\n", f.name);
    }
  }
  return picked;
}

template <size_t N>
static void fetchDue(const Feed *const (&feeds)[N], RefetchTimer (&timers)[N]) {
  for (size_t i = 0; i < N; i++) {
    if (feeds[i]->fetch && timers[i].due(feeds[i]->refetchMs)) feeds[i]->fetch();
  }
}

template <size_t N>
static void showAll(const Feed *const (&feeds)[N], long nowEpoch) {
  for (const Feed *f : feeds) if (hasData(*f)) f->show(nowEpoch);
}

static void fetchAlerts() {
  static RefetchTimer timers[COUNT(ALERTS)];
  fetchDue(ALERTS, timers);
}

//        _______________
//   _____|_[]_[]_[]_[]__|__
//  |_ East Broadway  <-> F  |
//  |_o_______________o______|
//     O-O               O-O
//
// The plan, each pass:
// - if a countdown's big day is here, that and any alerts are the whole show
// - fetch the always-on feeds that are due
// - pick this cycle's random feeds, fetching only those (see pickFeeds())
// - draw everything from the caches
void runCycle() {
  for (const Countdown *c : COUNTDOWNS) {
    const Phase *phase = currentPhase(*c, (long)time(nullptr));
    if (phase && phase->takeover) {
      phase->show(localMinutes((long)time(nullptr)));
      progReset();
      fetchAlerts();
      progFinish();
      showAll(ALERTS, (long)time(nullptr));
      return;
    }
  }

  progReset();  // start a fresh loading clock for whatever fetches fire below

  fetchAlerts();
  static RefetchTimer timers[COUNT(ALWAYS)];
  fetchDue(ALWAYS, timers);
  const Feed *picks[COUNT(RANDOM_FEEDS)];
  int numPicks = pickFeeds(picks);

  progFinish();  // scramble the loading clock away

  // current time: NTP if we have it, else the fetch clock plus elapsed
  long nowEpoch = (long)time(nullptr);
  if (nowEpoch < CLOCK_VALID) nowEpoch = trainsClock();

  for (const Countdown *c : COUNTDOWNS) {
    const Phase *phase = currentPhase(*c, nowEpoch);
    if (phase && random(phase->oneIn) == 0) phase->show(localMinutes(nowEpoch));
  }
  showAll(ALERTS, nowEpoch);
  showAll(ALWAYS, nowEpoch);
  for (int i = 0; i < numPicks; i++) picks[i]->show(nowEpoch);
}

// The tables laid end to end: `i` is a countdown or a feed, or neither past the end.
static const Countdown *countdownAt(size_t i) { return i < COUNT(COUNTDOWNS) ? COUNTDOWNS[i] : nullptr; }
static const Feed *feedAt(size_t i) {
  i -= COUNT(COUNTDOWNS);
  if (i < COUNT(ALERTS)) return ALERTS[i];
  i -= COUNT(ALERTS);
  if (i < COUNT(ALWAYS)) return ALWAYS[i];
  i -= COUNT(ALWAYS);
  return i < COUNT(RANDOM_FEEDS) ? RANDOM_FEEDS[i].feed : nullptr;
}

const char *nameAt(size_t i) {
  if (const Countdown *c = countdownAt(i)) return c->name;
  const Feed *f = feedAt(i);
  return f ? f->name : nullptr;
}

void playAt(size_t i) {
  long now = (long)time(nullptr);
  bool shown = false;
  if (const Countdown *c = countdownAt(i)) {
    const Phase *phase = currentPhase(*c, now);
    if (phase) phase->show(localMinutes(now));
    shown = phase;
  } else if (const Feed *f = feedAt(i)) {
    progReset();
    if (f->fetch) f->fetch();
    progFinish();
    shown = hasData(*f) && f->show((long)time(nullptr));
  }
  if (!shown) showFadeFrame(String("NO ") + nameAt(i), 2000);
}

void demoFeeds() {
  String wanted = "," DEMO_FEEDS ",";
  for (size_t i = 0; const char *name = nameAt(i); i++) {
    if (wanted == ",all," || wanted.indexOf(String(",") + name + ",") >= 0) playAt(i);
  }
}

void demoCountdowns() {
  for (const Countdown *c : COUNTDOWNS) {
    if (!*c->enabled) continue;
    for (size_t i = 0; i < c->numPhases; i++) {
      const Phase &p = c->phases[i];
      if (p.show) p.show(phaseEnd(p, localMinutes((long)time(nullptr))) - 1);
    }
  }
}

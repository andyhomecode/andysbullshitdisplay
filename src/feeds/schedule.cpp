#include "feeds/schedule.h"
#include "countdowns/countdowns.h"
#include "feeds/feed.h"

#define COUNT(a) (sizeof(a) / sizeof(a[0]))

// Shown every cycle, in this order, whenever they have something: the
// countdowns, then urgent alerts, then the rest. They always fetch, each on
// its own clock.
static const Feed *const ALWAYS[] = {
  &retirementFeed,
  &gtaFeed,
  // urgent alerts
  &ntfyUrgentFeed,
  &nwsAlertFeed,
  &oemAlertFeed,
  &quakeFeed,
  &squawkFeed,
  &auroraFeed,
  // and the rest
  &ntfyFeed,
  &planeFeed,
  &sonosFeed,
};

// Everything else. Each cycle picks RANDOM_FEEDS_PER_CYCLE of these up front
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
// if it's due, until RANDOM_FEEDS_PER_CYCLE of them have data. Fills `out` and
// returns how many it found.
static int pickFeeds(const Feed *out[RANDOM_FEEDS_PER_CYCLE]) {
  static RefetchTimer timers[COUNT(RANDOM_FEEDS)];
  bool tried[COUNT(RANDOM_FEEDS)] = {false};
  int picked = 0;
  while (picked < RANDOM_FEEDS_PER_CYCLE) {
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

//        _______________
//   _____|_[]_[]_[]_[]__|__
//  |_ East Broadway  <-> F  |
//  |_o_______________o______|
//     O-O               O-O
//
// The plan, each pass:
// - fetch the always-on feeds that are due
// - pick this cycle's random feeds, fetching only those (see pickFeeds())
// - draw everything from the caches
void runCycle() {
  progReset();  // start a fresh loading clock for whatever fetches fire below

  static RefetchTimer timers[COUNT(ALWAYS)];
  for (size_t i = 0; i < COUNT(ALWAYS); i++) {
    const Feed &f = *ALWAYS[i];
    if (f.fetch && timers[i].due(f.refetchMs)) f.fetch();
  }
  const Feed *picks[RANDOM_FEEDS_PER_CYCLE];
  int numPicks = pickFeeds(picks);

  progFinish();  // scramble the loading clock away

  // current time: NTP if we have it, else the fetch clock plus elapsed
  long nowEpoch = (long)time(nullptr);
  if (nowEpoch < CLOCK_VALID) nowEpoch = trainsClock();

  for (const Feed *f : ALWAYS) if (hasData(*f)) f->show(nowEpoch);
  for (int i = 0; i < numPicks; i++) picks[i]->show(nowEpoch);
}

const Feed *feedAt(size_t i) {
  if (i < COUNT(ALWAYS)) return ALWAYS[i];
  i -= COUNT(ALWAYS);
  return i < COUNT(RANDOM_FEEDS) ? RANDOM_FEEDS[i].feed : nullptr;
}

void playFeed(const Feed &f) {
  progReset();
  if (f.fetch) f.fetch();
  progFinish();
  if (!hasData(f) || !f.show((long)time(nullptr))) showFadeFrame(String("NO ") + f.name, 2000);
}

void demoFeeds() {
  String wanted = "," DEMO_FEEDS ",";
  for (size_t i = 0; const Feed *f = feedAt(i); i++) {
    if (wanted == ",all," || wanted.indexOf(String(",") + f->name + ",") >= 0) playFeed(*f);
  }
}

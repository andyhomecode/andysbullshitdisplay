# Contributing

Issues and pull requests are welcome. So are dumb ideas; most of this is dumb ideas.

You don't need the hardware. You need [PlatformIO](https://platformio.org/), a C++ compiler and curl:

```sh
tools/preview --list
tools/preview voyager "south pole"
```

## Adding a feed

A feed is one file that gets some data and draws it. Here's a whole one, `src/feeds/south_pole.cpp`:

```cpp
#include "feeds/feed.h"

// Temperature and wind chill at the South Pole, via Open-Meteo.
#define POLE_URL        "https://api.open-meteo.com/v1/forecast?latitude=-90&longitude=0&current=temperature_2m,apparent_temperature&temperature_unit=fahrenheit"
#define POLE_REFETCH_MS 1800000  // 30 min

static float g_poleF = -1000, g_poleFeelsF = -1000;  // -1000 = no reading yet

static void fetchPole() {
  JsonDocument doc;
  if (!fetchJson({"POLE", POLE_URL}, doc)) return;
  g_poleF      = doc["current"]["temperature_2m"] | g_poleF;
  g_poleFeelsF = doc["current"]["apparent_temperature"] | g_poleFeelsF;
  Serial.printf("POLE: %.1fF, feels %.1fF\n", g_poleF, g_poleFeelsF);
}

// S. POLE, "-10F", "FEELS -22F".
static bool showPole(long) {
  if (g_poleF <= -1000) return false;
  showHeader(center8(foldDots("S. POLE")));
  showFrame(center8(String((int)roundf(g_poleF)) + "F"), 2500);
  if (g_poleFeelsF > -1000) showFadeFrame(String("FEELS ") + (int)roundf(g_poleFeelsF) + "F", 2000);
  return true;
}

const Feed southPoleFeed = {"south pole", showPole, [] { return g_poleF > -1000; }, fetchPole, POLE_REFETCH_MS};
```

That last line is the whole deal: a name, how to show it, whether there's anything to show, how to fetch it, and how often
at most. `nullptr` for the third means "always", and for the fourth, "nothing to fetch".

1. Write yours in `src/feeds/`.
2. Declare it in `src/feeds/feed.h`: `extern const Feed southPoleFeed;`
3. Give it a row in `src/feeds/schedule.cpp`: `{ 1, &southPoleFeed },`. The number is how often it gets picked, next to
   everyone else's. Most are 1 to 3.
4. Look at it:

   ```
   $ tools/preview "south pole"
   south pole
       1.4s  | S. POLE |
       2.6s  |  -10F  |
       3.4s  |FEELS -22F|
   ```

   `--play` animates it, `--log` adds the `Serial` output.
5. If a new owner might want to change something about it, put that in `src/config.h`.
6. Add a line to `README.md`, and to `docs/data-sources.md` with anything surprising about the API.

The rules about eight columns, memory, and what to do when the network fails are in [AGENTS.md](AGENTS.md). They're short.

## Adding a countdown

Also one file. `src/countdowns/birthday.cpp`:

```cpp
#include "countdowns/countdowns.h"

static const LocalTime BIRTHDAY = {2027, 3, 14, 0, 0};

static void showDays(long now) {
  showHeader("BIRTHDAY");
  showFrame(center8(String((localMinutes(BIRTHDAY) - now) / 1440 + 1) + " DAYS"), 2500);
}

const char *const FRAMES[] = {"HAPPY", "BIRTH", "DAY"};
static void showTheDay(long) { showParty(FRAMES, 3, "HAPPY BIRTHDAY"); }

static const Phase PHASES[] = {
  // until (local)      1 in  takeover
  {{2027, 3, 14, 0, 0}, 5,    false,   showDays},
  {{2027, 3, 15, 0, 0}, 1,    true,    showTheDay},
};
const Countdown birthdayCountdown = {"birthday", &settings.showBirthday, PHASES, 2};
```

Phases run in order, each until its time, and it's over after the last one. "1 in 5" shows it one cycle in five. A takeover
is the whole display, with nothing but urgent alerts between rounds, so save it for the day, and keep a round to a minute
or so. `EVERY_YEAR` for the year brings it back every year; see `new_year.cpp`.

Declare it in `countdowns.h`, give it a row in `COUNTDOWNS` in `schedule.cpp`, and add its switch to `config.h` and
`settings.h`. Then have a look at each phase: `tools/preview --at 2027-03-14T09:00 birthday`.

## Before you send it

```sh
pio run               # the firmware builds
pio test -e preview   # unit tests
test/replay.sh        # the frames for saved replies haven't changed
```

`replay.sh` needs an `include/secrets.h`. A plain copy of the example will do.

If your feed shows something rare, like an alert, add a reply to `test/replies/` that sets it off: the request on the first line,
the status code on the second, then the body. Name the feed in `test/replay.sh`, then run it with `--update` and check that
the new frames in `expected.txt` are what you meant. Write the replies yourself rather than pasting in someone's
article.

No keys, topics or email addresses in anything you commit.

# Working on Andy's Bullshit Display

ESP32-S3 firmware (PlatformIO, Arduino, C++11) that shows some fifty feeds, one at a time, on eight 14-segment
characters. This is for AI agents, and for people who'd rather not read a whole README.

## Commands

```sh
pio run                        # build the firmware
pio run -t upload              # build and flash (/dev/ttyACM0)
tools/preview --list           # feed names
tools/preview "wx now" dsn     # fetch for real, print the frames; no board needed
tools/preview --log --big dsn  # ...with the log, and the segments drawn out
tools/preview cycle            # one whole pass: countdowns, alerts, and the rest
pio test -e preview            # unit tests
test/replay.sh                 # every tricky feed against saved replies; --update if you meant to change them
```

If `pio` isn't on the PATH, it's `~/.platformio/penv/bin/pio`.

**Use `tools/preview` to check your work.** You can't see the display, and serial output doesn't work on Linux
with this board. Preview runs the same feed code and prints what would show. Only a person can say whether a new
animation looks good; ask them.

## Where things are

| | |
|---|---|
| `src/config.h` | Everything a new owner would change. Defaults only |
| `src/settings.h` | `settings`: the subset that can change at run time. Read these here, not from `config.h` |
| `src/main.cpp` | `setup()` and `loop()` |
| `src/feeds/feed.h` | `struct Feed`, every feed's `extern`, and the includes a feed needs |
| `src/feeds/schedule.cpp` | The tables: `COUNTDOWNS`, `ALERTS` and `ALWAYS` (every cycle, in order) and `RANDOM_FEEDS` (picked by weight) |
| `src/feeds/*.cpp` | One file per data source |
| `src/feeds/cap.*` | `showAlert()`, and which government alerts are worth showing |
| `src/countdowns/` | One-off countdowns. Each is a list of phases: until when, how often, what to show, and whether it takes over |
| `src/display/` | `display` (frames, scrolling, brightness), `transitions`, `glyphs`, `loading_clock` |
| `src/net/` | `http`, and `wifi_setup`: joining, rejoining, and the setup page it opens when it can't |
| `src/util/` | Time, text, distance |
| `host/` | The fake Arduino that `tools/preview` runs on |
| `test/replies/` | Hand-written API replies, and the frames they should give |
| `docs/data-sources.md` | Each API's quirks. Read its entry before touching a feed, add to it after |

## Adding a feed

1. `src/feeds/yours.cpp`: `fetchX()` fills static globals, `hasX()` says if there's anything, `showX(now)` draws. End with
   `const Feed yourFeed = {"name", showX, hasX, fetchX, REFETCH_MS};`
2. One `extern` line in `feed.h`.
3. One row in `schedule.cpp`.
4. A line each in `README.md`, `docs/data-sources.md` and `CHANGELOG.md`.

[CONTRIBUTING.md](CONTRIBUTING.md) has a whole one to copy.

## Rules of the house

**The display is eight columns.**
- `showFrame()` cuts at 8. `showFadeFrame()` scrolls the rest. If it might not fit, use the second one.
- `.` takes a whole column unless it goes through `foldDots()`. For numbers someone has to read, leave it the column.
- Hold numbers for at least 2 seconds. 4 or 5 if there's anything to work out. Skip units that are obvious.
- Blink the tag, never the text.
- Start with `showHeader()`, so people know what they're looking at.
- The font is ASCII. Text from the network goes through `asciiFold()` or `stripTags()` first.

**The network fails all the time.**
- Use `net/http.h`, never `HTTPClient`. A failed fetch keeps the last data and says nothing on the display.
- Give readings an age limit, or they'll still be up next week.
- Never restart the board over one feed.
- Fetches block the display. Keep them few, small and far apart, and respect the API's limits.

**Memory is tight.** 320 KB of RAM and no PSRAM. `fetchText()` and `fetchJson()` hold the whole reply, so over about 100 KB use
`fetchBigJson()`, `fetchChunks()` or a Range request. Use a filter when you want three fields out of fifty.

**C++11 and an old newlib.** No `timegm()` (use `daysFromCivil()`), no designated initializers, no `auto` parameters in
lambdas. `long` is 32 bits on the board and 64 on your PC.

**Time.** `time(nullptr)` is UTC seconds, and wrong until NTP answers: check it against `CLOCK_VALID`. `localtime_r()` is local to
`HOME_TZ`.

**Secrets.** Keys live in `include/secrets.h`, which is gitignored and stays that way. This repo is public: no keys, no
ntfy topic, no email addresses. Everything has to build without that file.

**Everything else.**
- Anything a file keeps to itself is `static`.
- A global's constructor must not use another file's globals. There's no promise about which goes first.
- `DEMO_*` in `config.h` are for trying things on the real display. They're all off in anything committed.
- Comments say why, not what. Jokes and ASCII art are welcome; `figlet` made most of the headers.
- The version is `VERSION` in `config.h`, with an entry on top of `CHANGELOG.md`. Keep that to a line or two per change.

## Things that will bite you

- adsb.fi (planes, squawks) allows one request a second: go through `fetchAdsb()`. Your PC shares that limit
  with the display. Plane routes are static files from adsb.lol; its API is slower, and more often wrong.
- NPR and ESPN turn away clients they don't recognize. `tools/preview` sends the firmware's User-Agent, which names
  this repo; `PREVIEW_UA` replaces it.
- A feed that's empty on purpose (no hurricane, no delays) prints `NO hurricane`. That's not an error; `! HTTP 500` is.
- `git blame` stops at the big split. `git blame -C -C` gets past it.

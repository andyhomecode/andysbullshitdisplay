# Changelog

The version number is `VERSION` in `src/config.h`.

## 10.4 - Dec 16, 2026

- Planes and emergency squawks come from adsb.fi. adsb.lol's 500 requests a day were gone by breakfast.
- Plane routes come from adsb.lol's daily files instead of its API: faster, and right more often.
- A plane whose route is nonsense shows without its origin, rather than not at all. Only JFK and Newark traffic is hidden.
- The plane flies in, towing its name.
- `tools/say` puts a message on the display, and `tools/cleartopic.sh` takes them all off. Deleted urgent messages stop blinking.
- Christmas days-left shows every other cycle. `DEMO_LOOP` repeats `DEMO_FEEDS` forever.
- The moon's on the moon: one each side of the title, growing from new into tonight's.

## 10.3 - Dec 16, 2026

- Christmas, every year: days left from Dec 1, where Santa's got to on the 24th, the whole display from 8pm with a live count to midnight, and a party all Christmas Day.

## 10.2 - Dec 16, 2026

- New Year's, every year: days left from Dec 26, the whole display from 8pm on the 31st, a live count to midnight, fireworks, and HAPPY NEW YEAR until 1am.
- Urgent alerts now take turns with any countdown that's taken over the display.
- `tools/preview cycle` plays one whole pass.

## 10.1 - Dec 16, 2026

- No more setup switch. When it can't join your Wi-Fi it opens `BULLSHIT`, its own network, with the setup page; it keeps trying yours too.
- A dropped connection gets a minute to come back before it restarts.
- Sonos checks every room. With the living room paused, the dining room never showed.
- Countdowns are lists of phases, so any of them can take over the display. `DEMO_COUNTDOWNS` replaces `DEMO_RETIREMENT_PARTY` and `DEMO_GTA`.
- The project is called andysbullshitdisplay now.

## 10.0 - Dec 16, 2026

- Same display, new insides: `main.cpp` (6,946 lines) is now a file per feed, plus `display/`, `net/` and `util/`.
- Everything you'd change to make it yours is in `src/config.h`. Countdowns, teams and horoscope signs included.
- `tools/preview` plays the feeds on a PC, no board needed. Unit and replay tests.
- A bad answer from the train feed no longer restarts the display. The setup page no longer shows the saved Wi-Fi password.
- Tide works again: NOAA stopped accepting "today" as a date.
- Night hours can wrap past midnight. `DEMO_FEEDS` takes alerts and countdowns too, or `all`; `DEMO_HEADERS`, `DEMO_MATHQUIZ` and `DEMO_WELL` are gone.

## 9.2 - Dec 16, 2026

- Eleven new feeds: Japan's 72 seasons, Voyager 1, NASA DSN, fireballs, 311, Wikipedia's top article, volcanoes, US debt, the Wallkill, NY power, South Pole.
- `DEMO_FEEDS` plays any feeds by name at boot.

## 9.1 - Dec 16, 2026

- New Paltz well feed: groundwater level, feet over or under the mean for the date, and record highs and lows.

## 9.0 - Dec 16, 2026

- ntfy messages: the latest one posted to your topic shows every cycle for 12h; urgent ones blink as an alert for 1h.

## 8.9 - Dec 16, 2026

- Wave transition: a solid sine hump rolls across, either way, and leaves the new text behind it.

## 8.8 - Oct 27, 2026

- Nate's GTA VI countdown, one cycle in 10; every cycle for TOMORROW and launch day. `DEMO_GTA` plays all three at boot.

## 8.7 - Oct 26, 2026

- Retirement countdown drops a shift at 3pm on its day. ONE MORE DAY, then RETIRED, party modes take over the display until 12:01am Thanksgiving. `DEMO_RETIREMENT_PARTY` plays both at boot.
- Glitch transition: random dim segments flicker, speeding up into a frame or slowing down out of one.

## 8.6 - Oct 19, 2026

- Train header: `E B'WAY` rolls through as a two-car train, like the bus.
- Citi Bike header: a three-column bike glyph rides in ahead of `CitiBike`. `DEMO_HEADERS` shows both at boot.

## 8.5 - Oct 19, 2026

- Philosophy feed: short quotes from Socrates, Plato, Aristotle and Spinoza.
- Deep Thoughts feed: Jack Handey quotes, at low frequency.

## 8.4 - Oct 19, 2026

- Night dimming: midnight to 6am, never above minimum brightness. `DEMO_NIGHT_DIM` forces it on.

## 8.3 - Oct 19, 2026

- Math quiz feed: multiply, divide, add, subtract, or pick the prime. `DEMO_MATHQUIZ` runs 15 at boot.

## 8.2 - Oct 19, 2026

- Headers land through random transitions (shutter, wipe, ripple, pistons, morph); full-width ones get an arrow highlight. `__AIR__` scrambles; `WX Now` is `Weather`.
- Missing Oct 20 shift; scramble-outs thin out before going dark; gap ahead of the bus banner.

## 8.1 - Oct 7, 2026

- Retirement countdown much louder: `RETIRED` scrambles, shakes and pulses; shifts only; new phrases.

## 8.0 - Oct 6, 2026

- Michele's retirement countdown, first every cycle, then `RETIRED!` through Dec 31.

## 7.9 - Oct 2, 2026

- Sonos shows every cycle while something's playing.
- New bus banner with wheels; `...` before the forecast.
- Word of the day in capitals, first sentence only; `&amp;` fixed in headlines.

## 7.8 - Oct 2, 2026

- Added a Sonos now-playing feed: Spotify, Sonos Radio, and NPR One episodes
  looked up in NPR's podcast feeds.
- Banners that scroll all the way through for buses (`[O O BUS O O]`), the
  forecast, tides (a wave around `TIDE`) and seasons.
- `Moon` fades in and out, centered; `**CO2**` scrambles in and out.

## 7.7 - Oct 1, 2026

- Added feeds: emergency squawks and aurora (alerts), airport delays,
  sports, yen, bitcoin, Tokyo, Japanese holidays, air quality, UV, water
  temperature, launches, asteroids, daylight, seasons, CO2, word of the day.
- Three random feeds per cycle, weighted by a `weight` column in `FEEDS`.

## 7.6 - Oct 1, 2026

- Added an NPR news feed: blinking `NEWS`, then a random top-10 headline.
- Added an S&P 500 feed: level, point and percent change; blinks on a 2%+ day.

## 7.5 - Oct 1, 2026

- Tokyo quake: `QUAKE` shakes, then a steady scroll of magnitude and
  distance from Kita City (`M5.2 74 KM NE OF KITA`); only M4.5+ now.

## 7.4 - Sep 28, 2026

- Magic 8 Ball intro is a pulsing `<8-BALL>` instead of a scroll.
- NYC OEM alerts show their age, go every-other-cycle after 12 h, and drop
  after 24 h.

## 7.3 - Sep 27, 2026

- Sunrise/sunset and tide times use a dash (`6-42am`); the colon drew as a
  vertical bar.

## 7.2 - Sep 27, 2026

- Each cycle picks its two random feeds first, then fetches only the alerts,
  the plane, and those two -- no more waiting on APIs for feeds not shown.

## 7.1 - Sep 27, 2026

- EONET trimmed to one daily query for the biggest iceberg; dropped the
  wildfire, volcano, and storm queries (too slow on the ESP32).
- Magic 8 Ball gets a `-* Magic 8 Ball *-` intro.

## 7.0 - Sep 27, 2026

- Display cycle is now: urgent alerts, then the plane (no longer exclusive),
  then 2 random feeds with data. Replaces the fixed order and the
  horoscope/holiday/EONET show percentages.
- Added a Magic 8 Ball feed; horoscope trimmed to its first sentence.

## 6.9 - Sep 27, 2026

- Fetch progress bar replaced with a dim 24h clock that scrambles in/out
  through segment noise, with one loading dot bouncing along the bottom.

## 6.8 - Sep 27, 2026

- Added NASA EONET: nearby wildfires, plus a random volcano / storm / iceberg
  tidbit.

## 6.7 - Sep 13, 2026

- Added a **next US holiday** novelty feed: `Holiday` header, the next
  holiday that's actually observed here (nationwide, or specifically listed
  for NY — some states get `Columbus Day`, others `Indigenous Peoples' Day`
  on the same date, and only one of those two lists NY), then a day
  countdown. Free, no-key [Nager.Date](https://date.nager.at/) API. Shown
  20% of the time (`HOLIDAY_SHOW_PCT`), same novelty treatment as the
  horoscope.

## 6.6 - Sep 13, 2026

- Moon phase now adds a third frame: days until whichever of the next
  new/full moon is sooner (`Full 13d`) — `daysToNew`/`daysToFull` are both
  just the distance from today's phase to that target offset in the
  synodic month, wrapped forward into the next cycle if this month's has
  already passed.

## 6.5 - Sep 13, 2026

- Citi Bike now shows a `CitiBike` header before the bike/dock counts, and
  the counts read out in full (`57 bikes` / `6 docks`) instead of the
  abbreviated `Citi 57b` / `Citi 6d`.

## 6.4 - Sep 13, 2026

- `progBegin()` now fades down to the progress bar's brightness
  (`fadeBrightnessBoth()`) instead of snapping straight to it
  (`setBrightnessBoth()`) — the last real frame before a fetch cycle was
  cutting from full brightness to dim instead of easing down like every
  other transition.

## 6.3 - Sep 13, 2026

- NYC OEM alert: added `oemIsVulnerablePersonAlert()` to filter out "Missing
  Vulnerable Adult Alert" notices. Confirmed live that these carry
  `category=Rescue`/`severity=Extreme`/`urgency=Immediate` — identical to a
  genuine rescue emergency's fields — so this matches on headline text
  (`"vulnerable"`) instead of blanket-excluding `category=="Rescue"`, which
  would risk hiding a real one.

## 6.2 - Sep 13, 2026

- Added three ambient/novelty feeds: **moon phase** (computed locally, no
  fetch), **sunrise/sunset** ([sunrise-sunset.org](https://sunrise-sunset.org/)),
  and the next **tide** at The Battery, NY (NOAA CO-OPS predictions). Also
  sets a real `TZ` (`EST5EDT,...`) after NTP sync so `localtime_r()` can
  format NY wall-clock times for display — `time()` itself is untouched and
  stays UTC.

## 6.1 - Sep 13, 2026

- Gave the plane section's fade/slide/marquee transition (`showFadeFrame()`,
  formerly `showPlaneFrame()`) to every other non-header content field.
- Progress bar now wraps back to column 0 instead of freezing when a pass
  has more than 8 HTTP calls.

## 6.0 - Sep 13, 2026

- Renamed the project to **Andy's Bullshit Display**.
- Added a **daily horoscope** novelty feed (Virgo/Capricorn/Aquarius), shown
  5% of the time.
- NYC OEM: a `Moderate`-severity alert now still shows when `urgency` is
  `Immediate` (e.g. a Flood Advisory) — see `OEM_MODERATE_IMMEDIATE_PASSES`.
- NWS alert tag changed from `NWS` to a centered `-=NWS=-`; alerts now only
  blink their source tag, not the scrolling message.
- WX conditions/forecast text is shown in full, in NWS's own mixed case,
  instead of abbreviated.

## 5.8 - Sep 12, 2026

- Added a **current conditions + short forecast** feed from NWS: `WX Now`
  header, temp/feels-like (only shown when it actually differs)/dew point as
  short frames, then conditions and the next `WXFC_PERIODS` (2) forecast
  periods as scrolling text — natural-language conditions text is
  variable-length, so (unlike the other new feeds) it scrolls rather than
  getting silently truncated at 8 columns. Common NWS wording gets shortened
  via `abbreviateForecast()` (`Thunderstorms`→`T-storms`, etc.) in mixed
  case, not forced uppercase — confirmed via the LED font table that `F`/`f`
  is the only letter in the whole alphabet that renders as an identical
  glyph on this display, so that one letter can look "shouted" even in
  properly-cased text; every other letter renders distinctly.

## 5.7 - Sep 12, 2026

- Added a **hurricane** feed: the nearest active Atlantic named storm (NHC's
  `CurrentStorms.json`), cycling alongside the trains/buses/Citi Bike/ISS
  like everything else — a `NOAA NHC` header frame, the storm's name in its
  natural case, strength (`CAT 3` or `TS 60mph`), distance + compass
  direction from home (`620mi SE`), and its own heading (`NW 12mph`, the cue
  for whether it's actually coming this way). Only Atlantic systems count and
  plain depressions are skipped (not named yet), but any named tropical storm
  or hurricane shows. This is an ambient "something's out there" ping like
  the Tokyo quake, not a warning — NWS and NYC OEM still own "it's about to
  hit you." Verified against the real ArduinoJson library (not just a
  reimplementation) that NHC sends `intensity` as a JSON *string* — `s["intensity"]
  | 0` silently returns 0 for that reason, so `fetchHurricane()` uses
  `.as<int>()` instead. Tested live on-device against a real active Pacific
  storm with the basin filter temporarily relaxed before restoring it to
  Atlantic-only.

## 5.6 - Sep 12, 2026

- Added two feeds, cycling alongside the trains/buses like everything else
  (fade + scroll transition, no special alert treatment): **Citi Bike** dock
  counts at Clinton St & Grand St (`Citi 57b` / `Citi 6d`), and a fun **ISS
  overhead** ping (`ISS OVER`) when the station's ground point is within
  `ISS_OVERHEAD_KM` (400 km) of home — a straight-line distance check, not a
  real sunlit/dark-sky visible-pass prediction. Citi Bike's `station_status.json`
  is a ~1 MB all-NYC-stations dump with no per-station query, too big to
  buffer or JSON-parse on an ESP32-S3 with no PSRAM, so `fetchCitibike()`
  streams the HTTP response and hand-scans for the two station IDs instead —
  see API Reference below.

## 5.5 - Sep 12, 2026

- NYC OEM alert's source tag now shows `OEM` plus its CAP `<category>`
  (e.g. `OEM GEO`) instead of a bare `NYC OEM`, since category is what
  decides whether an OEM alert qualifies at all as of 5.4 — showing it
  makes it obvious at a glance which bucket the alert fell into.

## 5.4 - Sep 12, 2026

- Fixed a bug where the NYC OEM alert could go blank even with a real active
  alert in the feed: the cheap "does this title look English" pre-filter
  (`oemTitleLooksEnglish()`) assumed only English items carry the
  `"Notify NYC - ..."` prefix, but a live "Public Pool Closure" alert's
  Yiddish/Urdu/Spanish/Russian/Polish/Korean translations all carried that
  same prefix too — six of them in a row burned through
  `OEM_MAX_CAP_FETCHES` before the real English item was ever reached. Now
  also requires the title to be plain ASCII, which real English titles are
  and nearly every translation isn't.
- Also added a `<category>` check to `capIsHighUrgency()`: a "Public Pool
  Closure" alert and a real "Basement Preparedness" flood-prep alert both
  had identical severity=Severe/urgency=Immediate (NYC's Everbridge setup
  tags almost everything that way), so severity/urgency alone couldn't tell
  a routine notice from a real one — but CAP `<category>` could (`Health`
  vs. `Geo`). `category == "Health"` is now excluded, same fails-open
  denylist style as severity/urgency. See "NYC OEM alert categories" under
  API Reference for the full CAP category table and why this is a denylist
  rather than an allowlist.

## 5.3 - Sep 12, 2026

- Plane spotter now filters out JFK-bound aircraft that were sneaking into
  the "LGA final" display. Geometry alone (bounding box + altitude) can't
  reliably tell LGA and JFK finals apart over Brooklyn — they can share the
  same approach heading depending on the day's runway configuration — so the
  existing adsb.lol `routeset` lookup (already used for the origin airport)
  is now also used to confirm the destination: a plane whose route plausibly
  resolves to somewhere other than LGA is hidden instead of shown with a
  blank origin. A route lookup that fails or is inconclusive still shows the
  plane as before (fails open, same as the OEM alert severity filter).

## 5.2 - Sep 12, 2026

- NYC OEM alert now shows the alert's actual title instead of its CAP `event`
  field, which for this feed is always the generic "Civil Emergency Message"
  SAME code name no matter what's happening. The title is cleaned of OEM's
  "Notify NYC - ... (NYC)" wrapper (e.g. `Basement Preparedness - 9/13`).
  OEM re-sends every alert once per language, so only the English copy
  (`senderName` = `NYCEM [English]`) is shown — translations are skipped via
  a free check on the RSS item's own title before any CAP doc is fetched,
  fixing a bug where a real active alert didn't display at all because its
  12 translations happened to sort ahead of the English item within the old,
  too-small item-scan limit.

## 5.1 - Sep 12, 2026

- Added a NYC OEM emergency alert feed (Notify NYC's live CAP feed), sharing
  a `CapAlert`/`capIsHighUrgency()` severity-urgency threshold with the NWS
  weather alert so both only interrupt the display for genuinely high-urgency
  events. Each alert now blinks its source tag (`NWS` / `NYC OEM`) before the
  event name.

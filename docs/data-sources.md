# Where the data comes from

Every API the display talks to, and what we learned the hard way about each. URLs and
refetch times live at the top of each file in `src/feeds/`.

- **Arrival data**: [`api.wheresthefuckingtrain.com/by-id/F16`](https://api.wheresthefuckingtrain.com/by-id/F16)
  — a free JSON proxy of the MTA's GTFS-realtime BDFM feed. Returns the station
  name plus `N` (northbound) and `S` (southbound) arrays of `{route, time}`.
- **Upstream**: [MTA GTFS-realtime feeds](https://www.mta.info/developers) — the
  BDFM feed at `https://api-endpoint.mta.info/Dataservice/mtagtfsfeeds/nyct%2Fgtfs-bdfm`
  is protobuf-encoded and no longer needs an API key, if you'd rather decode it
  on-device.
- **Bus arrivals**: [`bustime.mta.info/api/siri/stop-monitoring-v2.json?key=…&MonitoringRef=<stop>`](https://bustime.mta.info/wiki/Developers/SIRIStopMonitoring)
  — MTA BusTime SIRI. `MonitoredStopVisit[].MonitoredVehicleJourney`:
  `PublishedLineName` (an array — `["M14A-SBS"]`) and `MonitoredCall.ExpectedArrivalTime`
  (with fractional seconds — `isoToEpoch()` handles that). Needs a free key
  (<https://register.developer.obanyc.com/>). One stop's response is a few KB,
  parsed whole (no filter). Empty overnight when nothing's tracked.
- **ntfy messages**: [`ntfy.sh/<topic>/json?poll=1&since=latest`](https://docs.ntfy.sh/subscribe/api/) — one event
  per line, oldest first, kept 12h. A deleted message stays in there, with a `message_delete` event after it whose
  `sequence_id` is the message's `id`. `since=latest` returns that event if it's the last thing that happened, but
  `&priority=5` leaves it out, so urgent messages are picked out on our side.
- **Plane positions**: [`opendata.adsb.fi/api/v3/lat/{lat}/lon/{lon}/dist/{nm}`](https://github.com/adsbfi/opendata)
  — free, no key, personal use only, **one request a second** (`fetchAdsb()` waits its turn), and they ask
  for a credit with a link. Errors count towards a temporary block. Returns an `ac[]` array; we keep
  `category == "A3"` in the altitude band and inside the Brooklyn box, then take the highest `lat`.
  The `v2` version of this is deprecated, and calls the array `aircraft`. This was adsb.lol until they
  cut free use to [500 requests a day](https://www.adsb.lol/docs/open-data/api) (7,200 if you feed them);
  airplanes.live now wants a key.
- **Plane routes**: `vrs-standing-data.adsb.lol/routes/{first two letters}/{callsign}.json`
  ([the data](https://github.com/vradarserver/standing-data)) — static files behind Cloudflare, refreshed daily.
  No key, no quota that we know of, about 0.1 s. `404` for a callsign it doesn't know. The origin is the
  `_airports` entry just before the LGA one. If the route has JFK or EWR in it and not LGA, the plane is hidden;
  with none of the three, the route is wrong, and the plane is shown without an origin.
  This was adsb.lol's `POST /api/0/routeset` until 10.4. On 2026-12-16 it disagreed with
  the files on 9 planes of 15, and missed 6 LGA arrivals they had. Of the four servers behind its name, one
  didn't answer and one took ten seconds; the board remembers one address per name, so asking again doesn't help. adsbdb.com is often stale.
- **Weather alerts**: [`api.weather.gov/alerts/active?point={lat},{lon}`](https://www.weather.gov/documentation/services-web-api)
  — free, no key. Returns a GeoJSON `FeatureCollection`; we read
  `features[0].properties.event` (via an ArduinoJson filter, since full alert
  bodies are large) and show nothing when `features` is empty. Note this is
  `/alerts/active`, not `/points/` — the latter is just grid metadata.
- **Earthquakes**: [`earthquake.usgs.gov/fdsnws/event/1/query`](https://earthquake.usgs.gov/fdsnws/event/1/)
  `?format=geojson&latitude=&longitude=&maxradiuskm=&minmagnitude=4&orderby=time&limit=5`
  — free, no key, ~4 KB. `features[].properties`: `mag`, `place` (English),
  `time` (epoch **ms**), `tsunami` (0/1). We scan the 5 for the newest that's
  `mag >= EQ_MIN_MAG` or `tsunami` and under `EQ_MAX_AGE_S` old. Empty
  `features[]` = all clear.
- **NYC emergency alerts**: [`feeds.everbridge.net/feeds/453003085617722/rss/rss.xml`](https://a858-nycnotify.nyc.gov/)
  — Notify NYC's live CAP feed (linked from their homepage footer), free, no
  key. RSS `<item>`s don't carry severity/urgency/category (or language)
  themselves; each one's `<enclosure>`/`<link>` points at a full CAP XML doc
  (OASIS CAP v1.2) that does, so this is a two-hop fetch. OEM re-sends every
  alert once per language, so we scan up to `OEM_MAX_RSS_ITEMS` (40) RSS
  items cheaply (a free check on each `<title>`: English items are titled
  `"Notify NYC - ..."` **and** are plain ASCII — the prefix alone isn't
  enough, since some alert templates' translations carry it too, just
  followed by non-ASCII native-language text) and only spend an actual
  CAP-doc fetch, capped at `OEM_MAX_CAP_FETCHES` (6), on candidates that
  pass. The first candidate whose CAP doc confirms `senderName` =
  `NYCEM [English]` and whose `<severity>`/`<urgency>`/`<category>` aren't
  clearly low (`capIsHighUrgency()` in `feeds/cap.cpp` — see "NYC OEM alert
  categories" below for the `<category>` part) wins; its `<headline>`
  (cleaned of the "Notify NYC - ... (NYC)" wrapper) is what's shown. See
  `tools/nyc_oem_test.py` for the full research trail — it also covers the
  NYC Open Data Socrata dataset for this same feed
  (`data.cityofnewyork.us/resource/8vv7-7wx3.json`), which was investigated
  first but turned out to have no severity field and to have stopped updating
  entirely as of 2025-09-15, so it's reference-only, not used by the device.
- **Citi Bike docks**: [`gbfs.citibikenyc.com/gbfs/en/station_status.json`](https://gbfs.citibikenyc.com/gbfs/gbfs.json)
  — the standard [GBFS spec](https://github.com/MobilityData/gbfs) (General
  Bikeshare Feed Specification), free, no key; the link above is Citi Bike's
  own discovery feed listing all its GBFS endpoints. It has no per-station
  query, so this
  is always the full ~2500-station NYC dump (~1 MB) — far too big to buffer
  into a `String` or an ArduinoJson doc on an ESP32-S3 with no PSRAM (320 KB
  RAM total). `fetchCitibike()` instead streams the HTTP response through a
  small rolling buffer and hand-scans it for our two station IDs' `num_bikes_available`
  / `num_docks_available` fields — no JSON parsing at all, closing the
  connection once both are found. Clinton St & Grand St is actually two
  station IDs (Citi Bike split it into a main rack and a smaller overflow rack
  at some point); both are tracked and summed.
- **ISS position**: [`api.wheretheiss.at/v1/satellites/25544`](https://wheretheiss.at/w/developer)
  — free, no key, one small JSON object (`latitude`, `longitude`, ...). We
  haversine the distance from home to the ISS's `{latitude,longitude}` and
  flag "overhead" under `ISS_OVERHEAD_KM`. Deliberately not open-notify.org's
  `iss-pass` endpoint (a real visible-pass predictor with day/night and
  elevation-angle math) — that API has a history of flaky uptime, and this
  feed is a fun "something's up there" ping, not a real stargazing tool.
- **Hurricanes**: [`www.nhc.noaa.gov/CurrentStorms.json`](https://www.nhc.noaa.gov/CurrentStorms.json)
  — free, no key, but **no formal API docs**: NHC's own site JS uses this
  endpoint, it's not a published/versioned API like the others here, so there's
  no spec page to link — [nhc.noaa.gov/gis/](https://www.nhc.noaa.gov/gis/) is
  the closest thing (NHC's general GIS/data products page) but doesn't
  document this specific endpoint. Usually 0-1 active storms worldwide, rarely more than a
  handful in-season, so unlike Citi Bike this is small enough to filter and
  parse normally (an ArduinoJson `Filter` drops the GIS/advisory sub-objects
  bundled into every storm entry). `id` gives the basin (`al` = Atlantic);
  `classification` is `TD`/`STD`/`TS`/`STS`/`HU`/`EX`/`PTC`, and only
  depressions are skipped. **`intensity` (max sustained wind) arrives as a
  JSON string** (`"50"`), unlike `movementDir`/`movementSpeed`/
  `latitudeNumeric`/`longitudeNumeric`, which are real JSON numbers —
  confirmed by compiling the actual ArduinoJson header this project uses and
  testing both against real field shapes from the live feed:
  `s["intensity"] | 0` silently evaluates to `0` (the `|` fallback only
  converts when `is<T>()` already matches; it doesn't parse a string into a
  number), so `fetchHurricane()` uses `s["intensity"].as<int>()` instead,
  which does. Distance/bearing from home use the same haversine/bearing math
  as the ISS check. `movementDir`/`movementSpeed` are the storm's own
  heading/forward-speed, already in degrees/mph — no unit conversion needed
  (verified against a live public advisory's plain-text "MOVING ... AT 10
  MPH" wording, which matched the JSON field exactly).
- **Current conditions**: [`api.weather.gov/stations/KNYC/observations/latest`](https://www.weather.gov/documentation/services-web-api)
  — same host/docs as the weather alert above, free, no key. `KNYC` (Central
  Park) is the nearest observation station to home; found by hand via
  [`api.weather.gov/points/{lat},{lon}`](https://www.weather.gov/documentation/services-web-api),
  which returns an `observationStations` list — that discovery hop is done
  once at dev time, not on the device, same as `EQ_URL`'s hardcoded Tokyo
  coordinates. `properties.temperature`/`dewpoint`/`heatIndex`/`windChill` are
  real JSON numbers in **Celsius**, converted to °F in `cToF()`; `heatIndex`/
  `windChill` are `null` when conditions don't call for them, so "feels like"
  falls back to actual temp (and isn't shown at all unless it differs by
  ≥3°F). `textDescription` is the plain-language conditions string.
- **Short forecast**: [`api.weather.gov/gridpoints/OKX/34,42/forecast`](https://www.weather.gov/documentation/services-web-api)
  — same host/docs, also found via the one-time `/points/` lookup above
  (`OKX/34,42` is the forecast gridpoint for home). `properties.periods[]` is
  already relative to *now*, not fixed daily slots — checking at 11pm can mean
  `periods[0].name` is already `"Tonight"` — so the display shows NWS's own
  period name rather than assuming "today/tonight/tomorrow". `temperature` here
  is already in **°F** (unlike the Celsius observations above), so no
  conversion needed; only `name`/`shortForecast` are used. `shortForecast`
  strings get run through `abbreviateForecast()`'s word-substitution table
  (`Thunderstorms`→`T-storms`, `Chance`→`Chc`, etc.) before display.
- **Clock**: `configTime()` against [`pool.ntp.org`](https://www.ntppool.org/en/)
  and [`time.nist.gov`](https://tf.nist.gov/tf-cgi/servers.cgi) — not a feed,
  but every feed's "how many minutes until" math and the earthquake/OEM age
  windows depend on having a real clock. Falls back to the train feed's own
  `updated` timestamp if NTP hasn't synced yet. `setenv("TZ", "EST5EDT,...")` +
  `tzset()` right after gives `localtime_r()` real NY-local time (DST
  included), used only for display formatting (sunrise/sunset, tide) — `time()`
  itself stays UTC, so nothing upstream that already assumed UTC is affected.
- **Sunrise/sunset**: [`api.sunrise-sunset.org/json?lat=&lng=&formatted=0`](https://sunrise-sunset.org/api)
  — free, no key. `results.sunrise`/`results.sunset` come back as ISO-8601 UTC
  (parsed with the existing `isoToEpoch()`), then formatted to NY local time
  for display. Refreshed every 6h; times only actually shift by seconds/day.
- **Tides**: [`api.tidesandcurrents.noaa.gov/api/prod/datagetter`](https://api.tidesandcurrents.noaa.gov/api-helper/documentation.html)
  — NOAA CO-OPS, free, no key. `station=8518750` is The Battery, NY, the
  nearest published tide station to home; `product=predictions&interval=hilo`
  gives just the high/low turning points, not a full curve.
  `time_zone=lst_ldt` returns the station's own local time (already
  DST-adjusted) rather than UTC, so display just pulls hours/minutes out of
  the `"YYYY-MM-DD HH:MM"` string rather than doing its own timezone math.
  `range=48` from the start of today covers all of tomorrow too, so there's
  reliably a "next" tide to show even late at night. `begin_date` has to be a
  real date: `today` used to work there, and now gets a `400`. Refreshed every 4h.
- **Holidays**: [`date.nager.at/api/v3/NextPublicHolidays/US`](https://date.nager.at/)
  — free, no key. Returns upcoming US public holidays soonest-first; each
  entry carries `global` (observed nationwide) and, when `global` is false, a
  `counties` array of state codes (e.g. some states get `Columbus Day`,
  others `Indigenous Peoples' Day`, same date, different `counties` lists) —
  `fetchHoliday()` keeps the first entry that's either `global` or lists
  `US-NY`, so a state-specific holiday elsewhere in the list doesn't get
  shown as if it applied at home. Refreshed every 12h.
- **News**: [`text.npr.org`](https://text.npr.org/) — NPR's text-only site,
  ~6 KB of HTML, headlines in homepage order. `fetchNews()` keeps the first 10
  `<a class="topic-title">` texts, folded to plain ASCII. The RSS feeds
  (`feeds.npr.org/1001/rss.xml`) were skipped: newest-first, and they mix in
  the Up First newsletter and Spanish-language stories.
- **Stocks**: [`query1.finance.yahoo.com/v8/finance/chart/%5EGSPC`](https://query1.finance.yahoo.com/v8/finance/chart/%5EGSPC?interval=1d&range=1d)
  — free, no key, but undocumented, so it could break without notice.
  `fetchQuote()` reads `meta.regularMarketPrice` and `meta.chartPreviousClose`
  and computes the change itself. Outside market hours it's the last close.
  Same endpoint for `JPY%3DX` and `BTC-USD`.
- **Emergency squawks**: [`opendata.adsb.fi/api/v2/sqk/{code}`](https://github.com/adsbfi/opendata)
  — every aircraft worldwide on that squawk; usually an empty ~100-byte answer.
- **Airport status**: [`nasstatus.faa.gov/api/airport-status-information`](https://nasstatus.faa.gov/)
  — FAA, free, no key, ~2 KB of XML for the whole country.
- **Kp index**: [`services.swpc.noaa.gov/products/noaa-planetary-k-index.json`](https://www.swpc.noaa.gov/products/planetary-k-index)
  — NOAA SWPC, free, no key.
- **Sports**: [`site.api.espn.com/apis/site/v2/sports/{sport}/{league}/teams/{team}`](https://site.api.espn.com/apis/site/v2/sports/baseball/mlb/teams/nym)
  — unofficial, no key. 7-33 KB per team, so one team is refreshed per pass
  (a live game first), read off the stream only as far as `nextEvent`.
- **Tokyo weather, air quality, UV**: [Open-Meteo](https://open-meteo.com/)
  forecast and air-quality APIs — free, no key, ~400 bytes each.
- **Water temperature**: the same NOAA CO-OPS API as tides,
  `product=water_temperature`.
- **Well**: [USGS Water Data](https://api.waterdata.usgs.gov/docs/), site
  `USGS-414429074052001` — free, no key, 50 requests an hour. `latest-continuous` for the
  depth every 30 min, the statistics API (beta) once a day for the date's mean and extremes.
  The Wallkill is gauge `USGS-01371500`, same API.
- **Season**: a table in `feeds/micro_seasons.cpp`; dates from [nippon.com](https://www.nippon.com/en/features/h00124/).
- **Voyager 1**: [JPL Horizons](https://ssd-api.jpl.nasa.gov/doc/horizons.html).
- **NASA DSN**: the XML behind [DSN Now](https://eyes.nasa.gov/dsn/dsn.html); undocumented.
- **Fireball**: [JPL's fireball API](https://ssd-api.jpl.nasa.gov/doc/fireball.html).
- **311**: [NYC Open Data](https://data.cityofnewyork.us/d/erm2-nwe9), a day or two behind. The
  zip and the kinds of complaint are in `C311_URL`.
- **Wiki top**: [Wikimedia pageviews](https://wikimedia.org/api/rest_v1/).
- **Volcano**: [USGS HANS](https://volcanoes.usgs.gov/hans-public/).
- **US debt**: [Treasury Fiscal Data](https://fiscaldata.treasury.gov/datasets/debt-to-the-penny/).
- **NY power**: [NYISO](https://www.nyiso.com/real-time-dashboard) real-time fuel mix CSV.
- **South Pole**: Open-Meteo. All of these are free with no key.
- **Launches**: [`ll.thespacedevs.com/2.3.0/launches/upcoming/`](https://thespacedevs.com/llapi)
  — free tier is 15 requests an hour, so it's polled hourly.
- **Asteroids**: [`ssd-api.jpl.nasa.gov/cad.api`](https://ssd-api.jpl.nasa.gov/doc/cad.html)
  — NASA/JPL close-approach data, free, no key.
- **Daylight**: the sunrise-sunset API again, `date=today` and
  `date=yesterday`, for `day_length`. Equinoxes and solstices are computed
  on the board (Meeus, *Astronomical Algorithms* ch. 27).
- **CO2**: [`gml.noaa.gov/.../co2_daily_mlo.txt`](https://gml.noaa.gov/ccgg/trends/data.html)
  — a ~570 KB file, fetched with `Range: bytes=-300` for just the last line.
- **Word of the day**: [`merriam-webster.com/wotd/feed/rss2`](https://www.merriam-webster.com/word-of-the-day)
  — ~50 KB, but read only until the first definition (~2.4 KB).
- **Natural events**: [`eonet.gsfc.nasa.gov/api/v3/events`](https://eonet.gsfc.nasa.gov/docs/v3)
  — NASA EONET, free, no key. Icebergs only, `magMin=` filtered to the
  giants; fetched once a day.

## NYC OEM alert categories

Every CAP alert (NYC OEM's included) carries an `<info><category>` field from
a fixed enum defined by the
[OASIS CAP v1.2 spec, §3.2.2](https://docs.oasis-open.org/emergency/cap/v1.2/CAP-v1.2-os.html):

| Value | Definition |
|-------|-----------|
| `Geo` | Geophysical (inc. landslide) |
| `Met` | Meteorological (inc. flood) |
| `Safety` | General emergency and public safety |
| `Security` | Law enforcement, military, homeland and local/private security |
| `Rescue` | Rescue and recovery |
| `Fire` | Fire suppression and rescue |
| `Health` | Medical and public health |
| `Env` | Pollution and other environmental |
| `Transport` | Public and private transportation |
| `Infra` | Utility, telecommunication, other non-transport infrastructure |
| `CBRNE` | Chemical, Biological, Radiological, Nuclear or High-Yield Explosive threat or attack |
| `Other` | Other events |

`capIsHighUrgency()` excludes `category == "Health"` — confirmed live on
2026-09-12, where a "Public Pool Closure" notice (`category=Health`) and a
real "Basement Preparedness" flood-prep alert (`category=Geo`) both carried
identical `severity=Severe`/`urgency=Immediate`, so severity/urgency alone
couldn't separate the routine notice from the real one.

**Missing Vulnerable Adult alerts** are excluded separately, by headline text
rather than category: confirmed live 2026-09-13 that a "Missing Vulnerable
Adult Alert" carries `category=Rescue`/`severity=Extreme`/`urgency=Immediate`
— the same fields a genuine rescue-in-progress would carry — so those fields
can't tell the two apart. `oemIsVulnerablePersonAlert()` in `feeds/cap.cpp` matches
`"vulnerable"` (case-insensitive) in the cleaned headline instead; blanket
excluding `category=="Rescue"` would risk hiding a real rescue emergency.

**This is deliberately a denylist of one confirmed-noisy category, not an
allowlist of "emergency" categories.** Don't be tempted to flip it to "only
show Geo/Met/Fire/Security/CBRNE/Rescue" — the same live check found NYC's
own category tagging doesn't reliably follow the spec's semantics: that
flood-prep alert was tagged `Geo`, not `Met`, even though the spec lists
flood as the *example* under `Met`. If NYC tags a real weather emergency,
power outage (`Infra`), or attack (`Security`/`CBRNE`) in some other category
than you'd expect from this table, an allowlist would hide it; a denylist
degrades to "shows one extra noisy category" at worst. If a future alert
type turns out to be similarly noisy, add its category here rather than
inverting the filter.

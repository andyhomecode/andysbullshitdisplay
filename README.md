# Andy's Bullshit Display

I need more dumb toys in my house, so I made this thing which displays planes I can see out the window,
subway and bus times for the area, NWS weather and NYC emergency alerts, hurricanes in the atlantic basin,
if the international space station is overhead (for now), weather conditions and forecasts, and other useless BS.

Waaaay too much info to be useful on a 8-character display, but why not.

![so professional in the case and everything](cased.jpeg)

![She may not look like much, but she's got it where it counts, kid.](photo.jpeg)

## Features

Every cycle, when there's something to say:

- **Countdowns**: Christmas, New Year's, Michele's retirement and Nate's GTA VI. Copy them or turn them off. On the big day, one can
  take over the whole display, and only stops for alerts.
- **Alerts**: urgent ntfy messages, NWS weather alerts, NYC emergency alerts, big quakes near Tokyo,
  planes nearby squawking an emergency, and an aurora that could reach this far south. The tag
  blinks; the text holds still so you can read it.
- **ntfy messages**: the latest one sent to your [ntfy.sh](https://ntfy.sh) topic, for 12h.
  `curl -d "Dinner's ready" ntfy.sh/<topic>`, and `-H "Priority: urgent"` makes it an alert for an hour.
  Or `tools/say "Dinner's ready"`, with `-u` for urgent. It looks for the topic in `$NTFY_TOPIC`, then in
  `~/code/andysbullshitdisplay/include/secrets.h`. `tools/cleartopic.sh` deletes them all.
- **Plane on approach**: the airliner about to land at LGA — flight, airline, type, altitude, origin.
- **Sonos**: what's playing in the living or dining room, asked of the speakers themselves.

Then three more, picked at random by weight from:

- **Getting around**: F trains both ways (`F↓  2min`), buses, Citi Bike, airport delays.
- **Weather**: conditions, forecast, AQI, UV, sunrise and sunset, day length, tide, harbor temperature,
  hurricanes, Tokyo, the South Pole.
- **Sky**: the ISS overhead, moon phase, the next launch, the next asteroid to miss us, Voyager 1, the last
  big fireball, and who NASA's Deep Space Network is talking to.
- **Earth**: a New Paltz well and the Wallkill River, volcanoes, the biggest iceberg, CO2, the next solstice or
  equinox, and which of Japan's 72 seasons it is.
- **News and numbers**: NPR headlines, Wikipedia's top article, sports, S&P 500, yen, bitcoin, US debt, what's
  generating New York's power, US and Japanese holidays, what the neighbors are calling 311 about.
- **Useless BS**: horoscope, Magic 8 Ball, math quiz, word of the day, dead philosophers, Deep Thoughts by
  Jack Handey.

All of it slides, wipes, ripples, glitches and scrambles its way on and off. While it's fetching, it's a clock.
Midnight to 6am it all goes dim.

Where each of these comes from: [docs/data-sources.md](docs/data-sources.md).

### How the plane spotter picks a plane

![LGA approach over Brooklyn: the bounding disc, the approach path, and the plane inside it](LGA-approach.png)

Polls adsb.fi for aircraft in a disc over Brooklyn, keeps only airliner-sized
traffic in the LGA approach altitude band, and shows the northern-most one
(closest to touchdown). A route lookup confirms it's actually LGA-bound
(not JFK, which shares the same airspace/altitude) before showing it — an
inconclusive lookup still shows the plane rather than hiding it. See
[docs/data-sources.md](docs/data-sources.md) for the endpoint details.

## Hardware

- [ESP32-S3 Wroom 1 Dev Board](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html) (or compatible board)
- 2x [Adafruit 14-Segment LED Backpacks, Product ID: 2157](https://www.adafruit.com/product/2157) (I2C addresses 0x70 and 0x71)
- [USB cable](https://www.amazon.com/dp/B0DF1RRT3N) for power and programming
- 3D printed a case using this cool [OpenSCAD](https://openscad.org/) Ultimate [Box Maker](https://www.thingiverse.com/thing:1264391) on a [Prusa Mini+](https://www.prusa3d.com/category/original-prusa-mini/)

### Pins

- **I2C SDA**: GPIO 9
- **I2C SCL**: GPIO 18

## Software Setup

### Prerequisites

- [PlatformIO](https://platformio.org/) — either the VS Code extension or the
  [Core CLI](https://docs.platformio.org/en/latest/core/installation/index.html)
  (`pio`). Developed on Linux.
- USB drivers for ESP32 (usually automatic on Linux)

### Installation

If you're the type to do this, you probably don't need instructions, but...

1. Clone or download this project.
2. `cp include/secrets.h.example include/secrets.h` and paste in your keys
   (see [Secrets](#secrets)). Optional — it builds fine without it.
3. Connect the ESP32 board via USB (it enumerates as `/dev/ttyACM0` on Linux;
   adjust `upload_port` / `monitor_port` in `platformio.ini` otherwise).
4. Build and flash, either way:

**VS Code / PlatformIO IDE** — open the folder, then the PlatformIO toolbar
buttons: ✓ build, → upload. Environment `freenove_esp32_s3_wroom` is the default.

**Command line** — with the [PlatformIO Core CLI](https://docs.platformio.org/en/latest/core/installation/index.html)
(`pio`). The env name is `freenove_esp32_s3_wroom`:

```sh
pio run                                          # compile only
pio run -t upload                                # compile + flash to the board
pio run -t upload -t monitor                     # ...then open the serial monitor
pio device list                                  # find the port if it isn't /dev/ttyACM0
pio run -t clean                                 # wipe build artifacts
```

If `pio` isn't on your `PATH`, PlatformIO's installer puts it at `~/.platformio/penv/bin/pio` (use that full
path — a distro-packaged `/usr/bin/pio` may not work).

### Secrets

API keys are compiled in from `include/secrets.h`, which is **gitignored** — it
never goes to GitHub. Copy the template and fill it in:

```
cp include/secrets.h.example include/secrets.h
```

| Key | Used for | Get one |
| --- | --- | --- |
| `BUSTIME_API_KEY` | MTA BusTime (the bus blocks) | <https://register.developer.obanyc.com/> |
| `NTFY_TOPIC` | ntfy messages | Make one up; anyone who knows it can post, so make it hard to guess |

No `secrets.h`, no problem: it still builds, and the buses and ntfy messages just stay dark.

### Dependencies

The project uses the following libraries (automatically installed via PlatformIO):
- Adafruit GFX Library
- Adafruit LED Backpack Library
- ArduinoJson

### Case

See links above for info, but you can just print the .STLs under case.  If you'd like to modify them, use OpenSCAD and there is a lovely configurator that the original author wrote!  


- 130mm wide
- 120mm deep
- 45mm tall

LED PCB hole is 12mm higher than the centerline of the LED display. Box is 45 high.  45/2= 22.5 - 12 = 10.5mm down from top

Back of the LED PCB needs to be 25mm behind the back of the plexiglass to accommodate for pins, connectors, and depth of LEDs.

screw holes on the 20mm x 80mm PCBs are 76mm apart

Screw mounts placed in tinkercad rather than OpenSCAD because I like to fiddle.

I cut a piece of red plexiglass to the size/shape of the end cap to be able to see the LED display through. 


More pictures coming

## Usage

### Initial Setup

1. Plug it in. With no WiFi to join, it opens its own network, `BULLSHIT` (no password).
2. Connect your phone/computer to that. The setup page should pop up; if not, go to `http://192.168.4.1` or whatever
   IP is shown.  HTTP only. No HTTPS.
3. Enter your WiFi SSID and password, then save. It restarts and joins.

Moved house, or changed the password? Same thing: when it can't join, the page comes back.

### Normal Operation

1. It connects to WiFi, shows its IP address, syncs the clock over NTP, and starts fetching.
2. If WiFi drops, it blinks `NO WI-FI` for a minute while it tries to get back on, then restarts.
3. If it still can't, it opens the setup page, and tries your WiFi again every few minutes. So after a power cut it sorts
   itself out once the router's up.

## Making it yours

Nearly everything is in [`src/config.h`](src/config.h), with comments: pins, home, the train station, bus stops, bike
docks, weather station, airports, teams, horoscope signs, the plane box, alert thresholds, night hours, and the
countdowns. Set `HOME_LAT`, `HOME_LON` and `HOME_TZ` first; a lot follows from those.

- **How often each feed shows**: the weights in [`src/feeds/schedule.cpp`](src/feeds/schedule.cpp). 0 is never.
- **How often each one fetches**: the `..._REFETCH_MS` at the top of its file in `src/feeds/`.
- **WiFi credentials**: in the ESP32's flash. To change them while the old ones still work, `pio run -t erase`,
  flash it again, and it'll ask.

A few feeds are about one particular place and need a new API, not a new setting: the trains, buses, NYC
emergency alerts, 311 and NY power. If you're somewhere else, set their weight to 0 (or take them out of `ALERTS`) and
write your own. It's one file; see [CONTRIBUTING.md](CONTRIBUTING.md).

## Trying it without the hardware

```sh
tools/preview --list              # every feed
tools/preview voyager "wx now"    # fetch and show a couple, as text
tools/preview --play voyager      # ...animated, segments and all
tools/preview cycle               # one whole pass, like the display does
tools/preview --at 2026-12-31T23:59 "new year"    # pretend it's some other time
tools/preview --sonos <speaker's IP> sonos        # Sonos needs to be told where to look
tools/preview --help              # the rest
```

It's the same code the board runs, with the LEDs and the Arduino libraries faked. Needs PlatformIO, a C++ compiler
and curl.

## Troubleshooting

- **No serial output**: 9600 baud, and it doesn't work on Linux for some reason. Use `tools/preview --log`.
- **WiFi not connecting**: it opens the setup page (`BULLSHIT`) by itself; check the password there. 2.4 GHz only.
- **Displays not working**: check the I2C connections and addresses (0x70 and 0x71).
- **Board not detected**: try a different USB port/cable or press the reset button.
- **All trains show `NOW` or the wrong minutes**: NTP didn't sync. The code falls back to the feed's own clock, which
  can be a little stale.
- **A feed never shows**: run it in `tools/preview --log` and see what it says.

## The code

[AGENTS.md](AGENTS.md) has the map of the source and the rules of the house. It's written for AI agents, but it's the
shortest way in for people, too. [CHANGELOG.md](CHANGELOG.md) is how it got like this.

## Ideas

- **Print button**: a momentary button (GPIO 14 to GND, `INPUT_PULLUP`) that
  prints a summary of the cached feeds (trains, weather, plane, Sonos,
  horoscope) on the Epson TM receipt printer at `192.168.1.16`. Send raw
  ESC/POS over TCP port 9100. Use an interrupt flag so a press isn't missed
  while a display animation is running.
- **USB keyboard instead**: the S3's native USB port can act as a USB host for a
  keyboard or keypad, with one key per printout or a type-and-print mode.
  Check whether that port supplies 5V to the keyboard.

## Contributing

Feel free to submit issues or pull requests for improvements! [CONTRIBUTING.md](CONTRIBUTING.md) walks through adding a
feed.

## License

[MIT](LICENSE). The data belongs to the people who publish it, and each has its own terms.

## Credits

- Train arrivals via [wheresthefuckingtrain.com](https://wheresthefuckingtrain.com/) proxying the MTA GTFS-realtime feed.
- Bus arrivals via [MTA BusTime](https://bustime.mta.info/) (SIRI).
- Plane positions and emergency squawks via [adsb.fi](https://adsb.fi/), routes via [adsb.lol](https://adsb.lol/); airline names from a small built-in table.
- Weather alerts, current conditions, and forecasts via [api.weather.gov](https://www.weather.gov/documentation/services-web-api) (NWS).
- NYC emergency alerts via [Notify NYC](https://a858-nycnotify.nyc.gov/) (NYC Office of Emergency Management).
- Earthquakes via the [USGS FDSN event API](https://earthquake.usgs.gov/fdsnws/event/1/).
- Airport status via the [FAA](https://nasstatus.faa.gov/); geomagnetic data via [NOAA SWPC](https://www.swpc.noaa.gov/).
- Scores via [ESPN](https://www.espn.com/); Tokyo weather, air quality and UV via [Open-Meteo](https://open-meteo.com/).
- Launches via [The Space Devs](https://thespacedevs.com/); asteroid flybys via [NASA/JPL](https://ssd-api.jpl.nasa.gov/).
- CO2 via [NOAA GML](https://gml.noaa.gov/ccgg/trends/); word of the day via [Merriam-Webster](https://www.merriam-webster.com/word-of-the-day).
- Citi Bike dock counts via the [GBFS](https://github.com/MobilityData/gbfs) feed.
- ISS position via [wheretheiss.at](https://wheretheiss.at/w/developer).
- Hurricane tracking via the [National Hurricane Center](https://www.nhc.noaa.gov/).
- Sunrise/sunset via [sunrise-sunset.org](https://sunrise-sunset.org/).
- Tide predictions via [NOAA CO-OPS](https://api.tidesandcurrents.noaa.gov/api-helper/documentation.html), station 8518750 (The Battery, NY).
- Holidays via [Nager.Date](https://date.nager.at/).
- Headlines via [NPR](https://text.npr.org/).
- S&P 500 quotes via [Yahoo Finance](https://finance.yahoo.com/quote/%5EGSPC/).
- Natural events via [NASA EONET](https://eonet.gsfc.nasa.gov/).
- ESP32 code reused from Andy's ADS-B plane spotter, itself reused from Andy's Ping Tester project. https://github.com/andyhomecode/pingtester
- Uses open-source libraries and APIs.

//     _              _       _
//    / \   _ __   __| |_   _( )___
//   / _ \ | '_ \ / _` | | | |// __|
//  / ___ \| | | | (_| | |_| | \__ \ .
// /_/   \_\_| |_|\__,_|\__, | |___/
//                      |___/
//  ____        _ _     _     _ _
// | __ ) _   _| | |___| |__ (_) |_
// |  _ \| | | | | / __| '_ \| | __|
// | |_) | |_| | | \__ \ | | | | |_
// |____/ \__,_|_|_|___/_| |_|_|\__|
//  ____  _           _
// |  _ \(_)___ _ __ | | __ _ _   _
// | | | | / __| '_ \| |/ _` | | | |
// | |_| | \__ \ |_) | | (_| | |_| |
// |____/|_|___/ .__/|_|\__,_|\__, |
//             |_|            |___/
//
// Andy Maxwell | github.com/andyhomecode/andysbullshitdisplay
// 2025 12 25, repurposed 2026 09 07, recombined 2026 09 09
//
// Trains, planes, weather, alerts and a pile of other feeds on one pair of
// displays. This file is just setup and loop. Where the rest lives:
//   config.h     what you'd change to make it yours
//   feeds/       one file per thing it shows; schedule.cpp decides when
//   countdowns/  one-off countdowns to a particular day
//   display/     the LEDs: frames, scrolling, transitions, the loading clock
//   net/         HTTP, and the Wi-Fi setup page
//   util/        time, text and distance helpers
//
// Hardware: ESP32-S3 Wroom 1 Dev Board, two Adafruit 14-segment
// LED backpacks (0x70 / 0x71).
//
// for the ESP32-S3 Wroom 1 Dev Board,
// use the COM port, not USB
//
// built on PlatformIO on linux

#include <Arduino.h>
#include <Wire.h>
#include <time.h>
#include "config.h"
#include "display/display.h"
#include "display/transitions.h"
#include "feeds/schedule.h"
#include "net/wifi_setup.h"
#include "util/time_utils.h"

//  ____       _
// / ___|  ___| |_ _   _ _ __
// \___ \ / _ \ __| | | | '_ \
//  ___) |  __/ |_| |_| | |_) |
// |____/ \___|\__|\__,_| .__/
//                      |_|

// NTP, so we can turn arrival timestamps into a countdown. time(nullptr) is
// UTC, like the feeds' timestamps; the time zone is for localtime_r().
static void startClock() {
  configTzTime(HOME_TZ, "pool.ntp.org", "time.nist.gov");
  for (int i = 0; i < 20 && time(nullptr) < CLOCK_VALID; i++) delay(250);
  Serial.printf("NTP epoch: %ld\n", (long)time(nullptr));
}

// Whichever DEMO_* are on in config.h; normally none.
static void runDemos() {
  if (DEMO_TRANSITIONS) demoTransitions();
  if (DEMO_COUNTDOWNS)  demoCountdowns();
  do {
    waitForWiFi();
    demoFeeds();
  } while (DEMO_LOOP);
}

void setup() {
  Serial.begin(9600);
  Serial.println("Board started");

  Wire.begin(SDA, SCL);  // SDA pin 9 and one in on LCD board, SLC pin 18 and rightmost on LCD board
  displayBegin();

  // title screen
  showText("Andy's Bullshit Display");
  showText(" V " VERSION);

  connectWiFi();  // or run the setup page until it can
  startClock();
  runDemos();
}


// **********************************************************
//  _                   
// | | ___   ___  _ __  
// | |/ _ \ / _ \| '_ \ 
// | | (_) | (_) | |_) |
// |_|\___/ \___/| .__/ 
//                |_|    
// **********************************************************

void loop() {
  Serial.println("Start of loop");

  waitForWiFi();

  // here's the meat
  runCycle();

  //
  //   .------------------------.
  //  ( Is this the uptown side? )
  //   `-----------.  ,---------'
  //     ___________\ |____________
  //   _|___________________________|_
  //  |  __   __   __   __   __   __  |
  //  |_|__|_|__|_|__|_|__|_|__|_|__|_|
  //  |_____________________________ _|
  //     (O)                   (O)
  //
}


//                       ,     ,
//                   ___('-&&&-')__
//                  '.__./     \__.'
//      _     _     _ .-'  6  6 \
//    /` `--'( ('--` `\         |
//   /        ) )      \ \ _   _|
//  |        ( (        | (0_._0)
//  |         ) )       |/ '---'
//  |        ( (        |\_
//  |         ) )       |( \,
//   \       ((`       / )__/
//    |     /:))\     |   d
//    |    /:((::\    |
//    |   |:::):::|   |
//    /   \::&&:::/   \
//    \   /;U&::U;\   /
//     | | | u:u | | |
//     | | \     / | |
// jgs | | _|   | _| |
//     / \""`   `""/ \
//    | __|       | __|
//    `"""`       `"""`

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
// LED backpacks (0x70 / 0x71), mode switch on GPIO 13.
//
// for the ESP32-S3 Wroom 1 Dev Board,
// use the COM port, not USB
//
// built on PlatformIO on linux

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <time.h>
#include "config.h"
#include "countdowns/countdowns.h"
#include "display/display.h"
#include "display/transitions.h"
#include "feeds/aircraft_names.h"
#include "feeds/schedule.h"
#include "net/wifi_setup.h"
#include "util/time_utils.h"

//  ____       _
// / ___|  ___| |_ _   _ _ __
// \___ \ / _ \ __| | | | '_ \
//  ___) |  __/ |_| |_| | |_) |
// |____/ \___|\__|\__,_| .__/
//                      |_|

void setup() {
  Serial.begin(9600);
  Serial.println("Board started");

  initLookups();  // airline + aircraft-type code tables for the ADS-B block

  pinMode(SWITCH_PIN, INPUT_PULLUP);  // enable the setup vs run switch

  Serial.print("in Setup\n");

  Wire.begin(SDA, SCL);  // SDA pin 9 and one in on LCD board, SLC pin 18 and rightmost on LCD board
  displayBegin();

  // title screen
  showText("Andy's Bullshit Display");
  showText(" V " VERSION);

  if (DEMO_TRANSITIONS)      demoTransitions();
  if (DEMO_RETIREMENT_PARTY) demoRetirement();
  if (DEMO_GTA)              demoGta();

  // If Setup switch is in RUN, try to connect to WiFi using stored creds
  if (digitalRead(SWITCH_PIN) == HIGH && connectToSavedWiFi()) {
    // Kick off NTP so we can turn arrival timestamps into a countdown.
    // Work in UTC (offset 0); the feed's timestamps carry their own offset.
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    for (int i = 0; i < 20 && time(nullptr) < CLOCK_VALID; i++) {
      delay(250);
    }
    Serial.printf("NTP epoch: %ld\n", (long)time(nullptr));

    // localtime_r() (sunrise/sunset/tide display formatting) needs a
    // real local zone, DST included -- time(nullptr) itself is unaffected by TZ,
    // so this doesn't touch anything upstream that already assumes UTC.
    setenv("TZ", HOME_TZ, 1);
    tzset();

    demoFeeds();
  }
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

  // check to see if the mode switch is set to SETUP
  if (digitalRead(SWITCH_PIN) == LOW) {
    // we're in setup mode

    // so show the web server and handle it.
    showText("*Setup*");
    startAccessPoint();  // we're not coming back from there.  It starts the wifi access point and web server.
  } else {


    if (WiFi.status() != WL_CONNECTED) {
      // ruh roh.  Not connected to wi-fi.
      showText("No Wi-fi");
      ESP.restart();  // maybe better luck next time?
    }

    if (g_wifiConnected) {

      // Michele's retirement party takes over the whole display: no fetches,
      // no feeds. NTP keeps the clock current on its own.
      if (showRetirementTakeover()) return;

      // here's the meat
      runCycle();
    } else {
      Serial.println("Not connected to Wi-Fi.");
      showText("No Wi-fi");
      ESP.restart();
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
  }
}

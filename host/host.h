#pragma once
// The PC side: what preview.cpp can ask of the fake hardware.
#include <Arduino.h>

enum HostDraw {
  DRAW_LIST,  // one line per frame you'd have time to read
  DRAW_BIG,   // the same, with the segments drawn out
  DRAW_PLAY,  // every frame, in place, at the speed of the real thing
};

enum HostNet {
  NET_LIVE,    // real requests
  NET_RECORD,  // real requests, and save the replies
  NET_REPLAY,  // saved replies only
};

extern HostDraw g_hostDraw;
extern HostNet  g_hostNet;
extern String   g_hostNetDir;   // where the replies are saved
extern bool     g_hostLog;      // print what the feeds send to Serial
extern String   g_hostSonosIp;  // a speaker to ask; see WiFiUdp.h
extern String   g_hostFeed;     // the one playing, to name its saved replies after

void hostSetEpoch(long epoch);
void hostFinishFrame();  // prints the frame still being held, if any

#pragma once
// Only here for finding the Sonos. No real search: the answer is whatever
// --sonos was given, or silence.
#include <Arduino.h>

extern String g_hostSonosIp;

class WiFiUDP {
 public:
  bool begin(int) { return true; }
  void beginPacket(IPAddress, int) {}
  void print(const char *) {}
  void endPacket() {}
  void stop() {}
  int parsePacket() { return g_hostSonosIp.length(); }
  int read(char *buf, size_t n) { return snprintf(buf, n, "Sonos"); }
  IPAddress remoteIP() { return IPAddress(g_hostSonosIp); }
};

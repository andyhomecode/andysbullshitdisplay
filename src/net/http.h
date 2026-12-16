#pragma once
//  _     _   _
// | |__ | |_| |_ _ __
// | '_ \| __| __| '_ \ .
// | | | | |_| |_| |_) |
// |_| |_|\__|\__| .__/
//               |_|
//
// Every feed's way onto the network. A feed normally wants fetchJson() or
// fetchText(); they log failures and step the loading clock for you.
#include <Arduino.h>
#include <ArduinoJson.h>
#include "config.h"

// adsb.lol 403s any request with a blank or generic User-Agent ("User-Agent
// too generic; include valid contact info."), and NWS asks for an identifying
// one, so every request sends a real UA with contact info.
#define USER_AGENT      "ads-b-esp32/5.8 (+https://github.com/andyhomecode/ads-b-esp32)"

bool fetchJson(const char *tag, const String &url, JsonDocument &doc);
bool fetchText(const char *tag, const String &url, String &out, const char *range = nullptr);

bool httpGet(const char *tag, const String &url, String &out, const char *range = nullptr);
bool httpGetHead(const char *tag, const String &url, unsigned int maxBytes, String &out);

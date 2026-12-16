#pragma once
//  _     _   _
// | |__ | |_| |_ _ __
// | '_ \| __| __| '_ \ .
// | | | | |_| |_| |_) |
// |_| |_|\__|\__| .__/
//               |_|
//
// Every feed's way onto the network. Each of these is one request: it logs
// its own failure as "<tag> HTTP <code>", moves the loading clock along, and
// returns false if there's nothing to use -- in which case a feed should keep
// showing what it had.
//
//   JsonDocument doc;
//   if (!fetchJson({"TIDE", TIDE_URL}, doc)) return;
#include <Arduino.h>
#include <ArduinoJson.h>
#include <functional>
#include "config.h"

// adsb.lol 403s any request with a blank or generic User-Agent ("User-Agent
// too generic; include valid contact info."), and NWS asks for an identifying
// one, so every request sends a real UA with contact info.
#define USER_AGENT      "ads-b-esp32/" VERSION " (+https://github.com/andyhomecode/ads-b-esp32)"

// What to ask for. The first two are usually all it takes.
struct HttpRequest {
  HttpRequest(const char *tag, const String &url, int timeoutMs = 5000)
      : tag(tag), url(url), timeoutMs(timeoutMs) {}

  const char *tag;                     // for the log
  String      url;
  int         timeoutMs;               // with no data arriving
  int         connectMs = 4000;
  int         streamMs  = 8000;        // all told, for fetchChunks() and fetchHead()
  const char *range     = nullptr;     // "bytes=-300" for just the end of a file

  // Not empty: POST this instead of a GET.
  String      body;
  const char *contentType = nullptr;
  const char *header      = nullptr;   // one more header, if it needs one...
  String      headerValue;             // ...and what to put in it
};

// Small replies: the whole thing, in memory. Up to about 100 KB.
bool fetchText(const HttpRequest &req, String &out);

// The same, parsed. `filter` marks the fields to keep, so a reply that's
// mostly things you don't want doesn't fill the heap with them:
// https://arduinojson.org/v7/how-to/deserialize-a-very-large-document/
bool fetchJson(const HttpRequest &req, JsonDocument &doc, const JsonDocument *filter = nullptr);

// Too big to hold. There's no PSRAM on this board, so these read as it comes.

// Parsed on the way in. `after` skips ahead: parsing starts right behind the
// first place it appears.
bool fetchBigJson(const HttpRequest &req, JsonDocument &doc, const JsonDocument &filter,
                  const char *after = nullptr);

// Hands over the reply a piece at a time, as C strings of up to 256
// characters, until `onChunk` returns false (it has what it came for) or
// maxBytes have gone by. Anything you're looking for can be split across two.
bool fetchChunks(const HttpRequest &req, size_t maxBytes,
                 const std::function<bool(const char *chunk)> &onChunk);

// Just the first maxBytes.
bool fetchHead(const HttpRequest &req, size_t maxBytes, String &out);

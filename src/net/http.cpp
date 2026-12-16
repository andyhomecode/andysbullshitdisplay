#include "net/http.h"
#include <HTTPClient.h>
#include "display/loading_clock.h"

// GET url into `out` -- the shared boilerplate for the small feeds.
// Logs "<tag> HTTP <code>" and returns false on anything but 200 (or 206,
// the answer to a Range request). Callers still do their own
// progBegin()/progEnd().
bool httpGet(const char *tag, const String &url, String &out, const char *range) {
  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  http.begin(url);
  if (range) http.addHeader("Range", range);
  int code = http.GET();
  if (code != HTTP_CODE_OK && code != HTTP_CODE_PARTIAL_CONTENT) {
    Serial.printf("%s HTTP %d\n", tag, code);
    http.end();
    return false;
  }
  out = http.getString();
  http.end();
  return true;
}


// Just the first maxBytes of a page, for ones too big to hold.
bool httpGetHead(const char *tag, const String &url, unsigned int maxBytes, String &out) {
  HTTPClient http;
  http.useHTTP10(true);  // a plain body, no chunk-size lines mixed in
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  http.begin(url);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("%s HTTP %d\n", tag, code);
    http.end();
    return false;
  }
  WiFiClient *stream = http.getStreamPtr();
  out = "";
  out.reserve(maxBytes);
  unsigned long start = millis();
  while (out.length() < maxBytes && millis() - start < 8000 &&
         (http.connected() || stream->available())) {
    if (!stream->available()) { delay(1); continue; }
    out += (char)stream->read();
  }
  http.end();
  return out.length() > 0;
}

// httpGet() as one step of the loading clock.
bool fetchText(const char *tag, const String &url, String &out, const char *range) {
  progBegin();
  bool ok = httpGet(tag, url, out, range);
  progEnd(ok ? '*' : 'X');
  return ok;
}

// fetchText(), parsed as JSON.
bool fetchJson(const char *tag, const String &url, JsonDocument &doc) {
  String body;
  if (!fetchText(tag, url, body)) return false;
  DeserializationError err = deserializeJson(doc, body);
  if (err) Serial.printf("%s JSON %s\n", tag, err.c_str());
  return !err;
}

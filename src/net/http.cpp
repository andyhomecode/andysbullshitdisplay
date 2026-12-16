#include "net/http.h"
#include <HTTPClient.h>
#include "display/loading_clock.h"

// Nested deeper than this is an error, not data. ArduinoJson's default of 10
// is too few for the bus feed.
#define JSON_NESTING 20

// Sends `req` and leaves the reply waiting in `http`. Good means 200, or 206,
// the answer to a Range request. The caller does http.end().
static bool send(HTTPClient &http, const HttpRequest &req) {
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(req.connectMs);
  http.setTimeout(req.timeoutMs);
  http.begin(req.url);
  if (req.range)       http.addHeader("Range", req.range);
  if (req.contentType) http.addHeader("Content-Type", req.contentType);
  if (req.header)      http.addHeader(req.header, req.headerValue);
  int code = req.body.length() ? http.POST(req.body) : http.GET();
  if (code == HTTP_CODE_OK || code == HTTP_CODE_PARTIAL_CONTENT) return true;
  Serial.printf("%s HTTP %d\n", req.tag, code);
  return false;
}

static bool parsed(const char *tag, const DeserializationError &err) {
  if (err) Serial.printf("%s JSON %s\n", tag, err.c_str());
  return !err;
}

bool fetchText(const HttpRequest &req, String &out) {
  progBegin();
  HTTPClient http;
  bool ok = send(http, req);
  if (ok) out = http.getString();
  http.end();
  progEnd();
  return ok;
}

bool fetchJson(const HttpRequest &req, JsonDocument &doc, const JsonDocument *filter) {
  String body;
  if (!fetchText(req, body)) return false;
  DeserializationOption::NestingLimit nesting(JSON_NESTING);
  return parsed(req.tag, filter
      ? deserializeJson(doc, body, DeserializationOption::Filter(*filter), nesting)
      : deserializeJson(doc, body, nesting));
}

bool fetchBigJson(const HttpRequest &req, JsonDocument &doc, const JsonDocument &filter,
                  const char *after) {
  progBegin();
  HTTPClient http;
  http.useHTTP10(true);  // a plain body, no chunk-size lines mixed in
  bool ok = send(http, req);
  if (ok && after && !http.getStream().find(after)) {
    Serial.printf("%s: no %s\n", req.tag, after);
    ok = false;
  }
  if (ok) {
    ok = parsed(req.tag, deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter),
                                         DeserializationOption::NestingLimit(JSON_NESTING)));
  }
  http.end();
  progEnd();
  return ok;
}

bool fetchChunks(const HttpRequest &req, size_t maxBytes,
                 const std::function<bool(const char *chunk)> &onChunk) {
  progBegin();
  HTTPClient http;
  http.useHTTP10(true);  // as above
  bool ok = send(http, req);
  if (ok) {
    WiFiClient *stream = http.getStreamPtr();
    char chunk[257];
    size_t total = 0;
    unsigned long start = millis();
    while ((http.connected() || stream->available()) && total < maxBytes &&
           millis() - start < (unsigned long)req.streamMs) {
      size_t n = stream->available();
      if (n == 0) { delay(1); continue; }
      if (n > sizeof(chunk) - 1) n = sizeof(chunk) - 1;
      if (n > maxBytes - total)  n = maxBytes - total;
      n = stream->readBytes(chunk, n);
      chunk[n] = '\0';
      total += n;
      if (!onChunk(chunk)) break;
    }
  }
  http.end();
  progEnd();
  return ok;
}

bool fetchHead(const HttpRequest &req, size_t maxBytes, String &out) {
  out = "";
  out.reserve(maxBytes);
  fetchChunks(req, maxBytes, [&](const char *chunk) { out += chunk; return true; });
  return out.length() > 0;
}

#pragma once
// The ESP32's HTTPClient, on top of the curl command -- or of replies saved
// by an earlier run; see host.cpp.
#include <Arduino.h>
#include <WiFi.h>
#include <vector>

#define HTTP_CODE_OK 200
#define HTTP_CODE_CREATED 201
#define HTTP_CODE_PARTIAL_CONTENT 206

class HTTPClient {
 public:
  void begin(const String &u) { url = u; headers.clear(); }
  void end() {}
  void setUserAgent(const String &ua) { userAgent = ua; }
  void setConnectTimeout(int) {}
  void setTimeout(int) {}
  void useHTTP10(bool) {}
  void addHeader(const String &name, const String &value) { headers.push_back(name + ": " + value); }
  int GET() { return send("GET", ""); }
  int POST(const String &body) { return send("POST", body); }
  int POST(uint8_t *body, size_t n) { return send("POST", std::string((char *)body, n)); }
  String getString() { return reply.body; }
  WiFiClient *getStreamPtr() { return &reply; }
  WiFiClient &getStream() { return reply; }
  bool connected() const { return reply.available() > 0; }

 private:
  int send(const char *method, const String &body);

  String url, userAgent;
  std::vector<String> headers;
  WiFiClient reply;
};

#include "net/wifi_setup.h"
#include <Arduino.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include "config.h"
#include "display/display.h"

// __        ___ _____ _   ___         ____             __ _
// \ \      / (_)  ___(_) / _ \ ___   / ___|___  _ __  / _(_) __ _
//  \ \ /\ / /| | |_  | | | | / __| | |   / _ \| '_ \| |_| |/ _` |
//   \ V  V / | |  _| | | | |_\__ \ | |__| (_) | | | |  _| | (_| |
//    \_/\_/  |_|_|   |_|  \__/___/  \____\___/|_| |_|_| |_|\__, |
//                                                          |___/
//
// If there's a saved network and it's up, join it. If not, the display becomes
// one: an open network with a tiny web form on it, to save the Wi-Fi name and
// password to flash.
//
// After a power cut the display is up long before the router is, so the page
// can't be a dead end: every few minutes it restarts and tries the saved
// network again, after a longer wait if someone's on the setup one.
#define JOIN_TIMEOUT_MS   20000UL
#define DROPPED_WAIT_MS   60000UL    // how long a lost connection gets to come back
#define SETUP_IDLE_MS     180000UL   // the page's time limit if nobody's on the setup network...
#define SETUP_BUSY_MS     600000UL   // ...and if someone is

static WebServer server(80);
static DNSServer dnsServer;
static Preferences preferences;  // flash; survives restarts and new firmware
static char htmlPage[2048];

// HTML template for the configuration page
static const char *htmlTemplate =
  "<!DOCTYPE html>\n"
  "<html>\n"
  "<head>\n"
  "  <title>Andy's Bullshit Display</title>\n"
  "</head>\n"
  "<body>\n"
  "  <h1>Andy's Bullshit Display</h1>\n"
  "  <p><a href=\"" PROJECT_URL "\">" PROJECT_URL "</a></p>\n"
  "  <h2>Configure WiFi</h2>\n"
  "  <form action=\"/save\" method=\"post\">\n"
  "    <label for=\"ssid\">SSID:</label><br>\n"
  "    <input type=\"text\" id=\"ssid\" name=\"ssid\" value=\"%s\"><br><br>\n"
  "    <label for=\"password\">Password:</label><br>\n"
  "    <input type=\"password\" id=\"password\" name=\"password\" placeholder=\"blank = keep the saved one\"><br><br>\n"
  "    <input type=\"submit\" value=\"Save\">\n"
  "  </form>\n"
  "</body>\n"
  "</html>\n";

static bool join(const String &ssid, const String &password) {
  WiFi.begin(ssid.c_str(), password.c_str());
  Serial.printf("Connecting to WiFi: %s\n", ssid.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < JOIN_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }
  return WiFi.status() == WL_CONNECTED;
}

static void sendPage() { server.send(200, "text/html", htmlPage); }

static void savePage() {
  if (!server.hasArg("ssid") || !server.hasArg("password")) {
    server.send(400, "text/html", "<h1>Invalid Input</h1>");
    return;
  }
  // No password for the same network means "keep the one you have". For a new
  // one, it means the network is open.
  bool sameNetwork = server.arg("ssid") == preferences.getString("ssid", "");
  if (server.arg("password").length() || !sameNetwork)
    preferences.putString("password", server.arg("password"));
  preferences.putString("ssid", server.arg("ssid"));

  server.send(200, "text/html", "<h1>Saved.</h1><p>It's restarting to try that network. "
              "If it can't get on, " SETUP_NETWORK " will be back in a minute, so you can have another go.</p>");
  delay(1000);
  ESP.restart();
}

// Never returns: it ends in a restart.
static void runSetupPage(const String &savedSsid) {
  WiFi.mode(WIFI_AP);  // and stop looking for the saved network; they'd share one radio
  WiFi.softAP(SETUP_NETWORK);  // no password, so you can get on from anything
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("AP started. IP: %s\n", ip.toString().c_str());

  // Prefill the form with the saved network -- but never its password: this
  // network is open, so anyone nearby can read the page.
  String ssid = savedSsid;
  ssid.replace("&", "&amp;");
  ssid.replace("\"", "&quot;");
  snprintf(htmlPage, sizeof(htmlPage), htmlTemplate, ssid.c_str());

  // Every name leads here, and every page leads to the form, which is what
  // makes a phone pop it up by itself.
  dnsServer.start(53, "*", ip);
  server.on("/", HTTP_GET, sendPage);
  server.on("/save", HTTP_POST, savePage);
  server.onNotFound([]() {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
  unsigned long start = millis();

  // Straight to the LEDs, with no animation: a phone waiting on the page
  // shouldn't have to wait on us. 192.168.4.1 is 8 digits, so it just fits.
  const String frames[] = {"JOIN", "WI-FI", SETUP_NETWORK, "THEN", "GO TO", foldDots(ip.toString())};
  const size_t numFrames = sizeof(frames) / sizeof(frames[0]);
  setBrightnessBoth(BRIGHT_FULL);
  for (;;) {
    writeRawFrame(center8(frames[millis() / 1500 % numFrames]));
    for (int i = 0; i < 20; i++) {
      dnsServer.processNextRequest();
      server.handleClient();
      delay(5);
    }
    unsigned long limit = WiFi.softAPgetStationNum() ? SETUP_BUSY_MS : SETUP_IDLE_MS;
    if (savedSsid.length() && millis() - start > limit) ESP.restart();
  }
}

void connectWiFi() {
  preferences.begin("wifi-creds", false);
  String ssid = preferences.getString("ssid", "");

  if (ssid.length() && join(ssid, preferences.getString("password", ""))) {
    Serial.printf("\nConnected to %s, IP %s\n", ssid.c_str(), WiFi.localIP().toString().c_str());
    showText("IP " + WiFi.localIP().toString());
    return;
  }
  if (ssid.length()) showText("Can't join " + ssid);
  runSetupPage(ssid);
}

void waitForWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  // ruh roh. The ESP32 keeps trying to rejoin on its own.
  Serial.println("Lost the WiFi");
  showFrame("NO WI-FI", 0);
  blink(true);
  for (unsigned long start = millis(); millis() - start < DROPPED_WAIT_MS; delay(250)) {
    if (WiFi.status() == WL_CONNECTED) {
      blink(false);
      return;
    }
  }
  ESP.restart();  // maybe better luck next time?
}

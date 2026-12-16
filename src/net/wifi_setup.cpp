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
// The captive-portal setup flow: an open AP + tiny web form to save WiFi
// creds to flash, used when the mode switch is in SETUP.
static WebServer server(80);
static DNSServer dnsServer;

// Buffer to hold the final HTML page
static char htmlPage[2048];

// Replace with default credentials if desired,
// don't need to since it'll spin up an AP and website for you to configure it.
static const char *DEFAULT_SSID = "MyWiFi";
static const char *DEFAULT_PASSWORD = "MyPassword";

// Timeout for connecting to Wi-Fi
const unsigned long WIFI_TIMEOUT_MS = 20000;

// store settings between sessions
static Preferences preferences;

bool g_wifiConnected = false;  // global variable to show WiFi state

// HTML template for the configuration page
static const char *htmlTemplate =
  "<!DOCTYPE html>\n"
  "<html>\n"
  "<head>\n"
  "  <title>uptown-f-esp32 Config</title>\n"
  "</head>\n"
  "<body>\n"
  "  <h1>Andy's uptown-f-esp32 WIFI Config</h1>\n"
  "  <p><a href=\"https://github.com/andyhomecode/ads-b-esp32\">https://github.com/andyhomecode/ads-b-esp32</a></p>\n"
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

static bool connectToWiFi(const char *ssid, const char *password) {
  WiFi.begin(ssid, password);
  Serial.printf("Connecting to WiFi: %s\n", ssid);

  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < WIFI_TIMEOUT_MS) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nConnected to %s\n", ssid);
    Serial.printf("IP Address: %s\n", WiFi.localIP().toString().c_str());

    char tempOut[20];
    sprintf(tempOut, "IP %s", WiFi.localIP().toString().c_str());
    showText(tempOut);
    return true;
  } else {
    Serial.println("\nFailed to connect.");

    char tempOut[20];
    for (int i = 0; i < 3; i++)
      showText("Wi-Fi Failed to Connect");

    return false;
  }
}

bool connectToSavedWiFi() {
  preferences.begin("wifi-creds", false);

  // get the stored Wifi credentials
  String ssid = preferences.getString("ssid", DEFAULT_SSID);
  String password = preferences.getString("password", DEFAULT_PASSWORD);
  g_wifiConnected = connectToWiFi(ssid.c_str(), password.c_str());
  return g_wifiConnected;
}

void startAccessPoint() {
  const char *apSSID = "SUBWAY-ESP32";
  const char *apPassword = "";  // no password,
                                //the Wifi AP is only on when the switch is in SETUP,
                                // and with Arduino's Harvard architecture there's very little attack surface for overflows or other such shenanigans

  if (g_wifiConnected) {
    // if we're already connected to wifi for some reason, restart so we can start the AP.
    ESP.restart();
  }

  showText("Connect to SUBWAY-ESP32...");

  WiFi.softAP(apSSID, apPassword);
  IPAddress IP = WiFi.softAPIP();
  Serial.printf("AP started. IP: %s\n", IP.toString().c_str());

  char tempOut[20];
  sprintf(tempOut, "IP %s", IP.toString().c_str());

  for (int i = 0; i < 3; i++)
    showText(tempOut);

  dnsServer.start(53, "*", IP);


  // Prefill the form with the saved network -- but never its password: this
  // AP is open, so anyone nearby can read the page.
  preferences.begin("wifi-creds", false);
  String ssid = preferences.getString("ssid", "");


  Serial.printf("ssid: %s\n", ssid.c_str());


  ssid.replace("&", "&amp;");
  ssid.replace("\"", "&quot;");
  snprintf(htmlPage, sizeof(htmlPage), htmlTemplate, ssid.c_str());


  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", htmlPage);
  });


  // preferences saves wifi creds to non-volatile memory on the ESP32
  server.on("/save", HTTP_POST, []() {
    if (server.hasArg("ssid") && server.hasArg("password")) {
      // No password for the same network means "keep the one you have". For a
      // new one, it means the network is open.
      bool sameNetwork = server.arg("ssid") == preferences.getString("ssid", "");
      if (server.arg("password").length() || !sameNetwork)
        preferences.putString("password", server.arg("password"));
      preferences.putString("ssid", server.arg("ssid"));

      server.send(200, "text/html", "<h1>Credentials Saved.</h1><p>Disconnect from setup Wi-Fi and flip switch to RUN. And catch some trains!</p>");
      delay(1000);
      ESP.restart();
    } else {
      server.send(400, "text/html", "<h1>Invalid Input</h1>");
    }
  });

  server.begin();

  // begin endless loop of waiting for requests and handling them.
  while (true) {

    // did someone flip the switch to Run from Setup?
    if (digitalRead(SWITCH_PIN) == HIGH) {
      // let them know and reboot.
      showText("-REBOOT-");
      delay(300);
      ESP.restart();
    }

    showText("-Setup-");
    dnsServer.processNextRequest();
    server.handleClient();
  }
}

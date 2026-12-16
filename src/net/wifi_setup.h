#pragma once

extern bool g_wifiConnected;  // global variable to show WiFi state

// Joins the network saved by the setup page. False if it can't.
bool connectToSavedWiFi();

// Opens the setup network and its page. Never returns: it ends in a restart.
void startAccessPoint();

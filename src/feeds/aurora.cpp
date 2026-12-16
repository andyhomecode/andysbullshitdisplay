#include "feeds/feed.h"
#include "feeds/cap.h"

//     _
//    / \  _   _ _ __ ___  _ __ __ _
//   / _ \| | | | '__/ _ \| '__/ _` |
//  / ___ \ |_| | | | (_) | | | (_| |
// /_/   \_\__,_|_|  \___/|_|  \__,_|
//
// NOAA SWPC's planetary K-index, the standard 0-9 geomagnetic storm scale,
// ~5 KB of JSON covering the last week in 3-hour steps. Kp 7+ (a strong, G3
// storm) is roughly when the aurora can reach NYC's latitude -- as it did in
// May 2024 -- so that's when it joins the urgent alerts. Rare by design.
#define KP_URL         "https://services.swpc.noaa.gov/products/noaa-planetary-k-index.json"
#define KP_REFETCH_MS  900000         // 15 min
#define KP_MAX_AGE_S   (6L * 3600)    // ignore a reading older than this

static float g_kp = -1;  // latest Kp; -1 when unknown or stale

static void fetchKp() {
  progBegin();
  String payload;
  if (!httpGet("KP", KP_URL, payload)) {
    progEnd('X');
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, payload)) {
    Serial.println("KP JSON parse error");
    progEnd('X');
    return;
  }
  JsonArray rows = doc.as<JsonArray>();
  if (rows.size() == 0) {
    progEnd('0');
    return;
  }

  // Oldest-first. Rows are objects today; SWPC used to send arrays of
  // strings (header row first), so accept either shape.
  JsonVariant last = rows[rows.size() - 1];
  float  kp;
  String when;
  if (last.is<JsonObject>()) {
    kp   = last["Kp"] | -1.0f;
    when = String(last["time_tag"] | "");
  } else {
    kp   = atof(last[1] | "-1");
    when = String(last[0] | "");
  }
  when.replace(' ', 'T');  // "2026-10-01 09:00:00.000" -> isoToEpoch()'s shape

  long now = (long)time(nullptr);
  if (now > CLOCK_VALID && now - isoToEpoch(when.c_str()) > KP_MAX_AGE_S) kp = -1;
  g_kp = kp;
  Serial.printf("KP: %.2f\n", g_kp);
  progEnd(g_kp >= 0 ? '*' : '0');
}

static bool showAurora(long) {
  char line[64];
  snprintf(line, sizeof(line), "Kp %.1f - northern lights possible, look north", g_kp);
  showAlert(center8("AURORA").c_str(), line);
  return true;
}

const Feed auroraFeed = {"aurora", showAurora, [] { return g_kp >= AURORA_KP; }, fetchKp, KP_REFETCH_MS};

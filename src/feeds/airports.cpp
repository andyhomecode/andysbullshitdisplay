#include "feeds/feed.h"

//     _    _                       _
//    / \  (_)_ __ _ __   ___  _ __| |_ ___
//   / _ \ | | '__| '_ \ / _ \| '__| __/ __|
//  / ___ \| | |  | |_) | (_) | |  | |_\__ \
// /_/   \_\_|_|  | .__/ \___/|_|   \__|___/
//                |_|
//
// FAA's national airport status feed (nasstatus.faa.gov), free, no key, ~2 KB
// of XML covering every US airport with something going on. We only care
// about EWR, LGA and JFK. The feed groups records by <Delay_type> -- ground
// stops, ground delay programs, general arrival/departure delays, closures --
// each record carrying its own <ARPT>. First (most serious) entry per airport
// wins.
#define FAA_URL         "https://nasstatus.faa.gov/api/airport-status-information"
#define FAA_REFETCH_MS  300000        // 5 min
#define NUM_FAA_AIRPORTS (sizeof(FAA_AIRPORTS) / sizeof(FAA_AIRPORTS[0]))

static String g_airportDelay[NUM_FAA_AIRPORTS];  // "LGA GROUND STOP - thunderstorms"; "" when normal

// "1 hour and 19 minutes" -> "1h19m", "16 minutes" -> "16m". Anything it
// can't make sense of comes back unchanged.
static String durShort(const String &s) {
  String out;
  int num = -1;
  for (unsigned int i = 0; i < s.length();) {
    if (isDigit(s[i])) {
      num = 0;
      while (i < s.length() && isDigit(s[i])) num = num * 10 + (s[i++] - '0');
    } else if (isAlpha(s[i])) {
      char unit = tolower(s[i]);
      while (i < s.length() && isAlpha(s[i])) i++;
      if (num >= 0 && (unit == 'h' || unit == 'm')) out += String(num) + unit;
      num = -1;
    } else {
      i++;
    }
  }
  return out.length() ? out : s;
}

static void fetchAirports() {
  progBegin();
  String xml;
  if (!httpGet("FAA", FAA_URL, xml)) {
    progEnd('X');
    return;
  }

  String found[NUM_FAA_AIRPORTS];
  int at = 0;
  while ((at = xml.indexOf("<Delay_type>", at)) >= 0) {
    int end = xml.indexOf("</Delay_type>", at);
    if (end < 0) break;
    String block = xml.substring(at, end);
    at = end;
    String kind = xmlTag(block, "Name");  // "Ground Stop Programs", ...

    for (int r = block.indexOf("<ARPT>"); r >= 0;) {
      int next = block.indexOf("<ARPT>", r + 6);
      String rec = block.substring(r, next < 0 ? block.length() : next);
      r = next;

      String arpt = xmlTag(rec, "ARPT");
      for (size_t i = 0; i < NUM_FAA_AIRPORTS; i++) {
        if (arpt != FAA_AIRPORTS[i] || found[i].length()) continue;
        String what;
        String reason = xmlTag(rec, "Reason");
        if (kind.indexOf("Ground Stop") >= 0) {
          what = "GROUND STOP";
          String until = xmlTag(rec, "End_Time");
          if (until.length()) what += " TIL " + until;
        } else if (kind.indexOf("Ground Delay") >= 0) {
          what = "DELAYS AVG " + durShort(xmlTag(rec, "Avg"));
        } else if (kind.indexOf("Closure") >= 0) {
          what = "CLOSED";
          reason = "";  // a raw NOTAM, far too long to scroll
        } else {
          what  = rec.indexOf("\"Arrival\"") >= 0 ? "ARR DELAYS " : "DEP DELAYS ";
          what += durShort(xmlTag(rec, "Min")) + "-" + durShort(xmlTag(rec, "Max"));
        }
        found[i] = String(FAA_AIRPORTS[i]) + " " + what;
        if (reason.length()) found[i] += " - " + reason;
      }
    }
  }

  int n = 0;
  for (size_t i = 0; i < NUM_FAA_AIRPORTS; i++) {
    g_airportDelay[i] = found[i];
    if (found[i].length()) {
      Serial.printf("FAA: %s\n", found[i].c_str());
      n++;
    }
  }
  if (!n) Serial.println("FAA: EWR/LGA/JFK normal");
  progEnd(n ? '*' : '0');
}

static bool hasAirportDelays() {
  for (size_t i = 0; i < NUM_FAA_AIRPORTS; i++)
    if (g_airportDelay[i].length()) return true;
  return false;
}

// DELAYS, then one scrolling line per affected airport.
static bool showAirports(long) {
  if (!hasAirportDelays()) return false;
  showHeader(center8("DELAYS"));
  for (size_t i = 0; i < NUM_FAA_AIRPORTS; i++)
    if (g_airportDelay[i].length()) showFadeFrame(g_airportDelay[i], 2000);
  return true;
}

const Feed airportsFeed = {"airports", showAirports, hasAirportDelays, fetchAirports, FAA_REFETCH_MS};

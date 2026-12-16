#include "feeds/feed.h"
#include <HTTPClient.h>
#include "feeds/cap.h"

//                          ___  _____ __  __
//   _ __  _   _  ___      / _ \| ____|  \/  |
//  | '_ \| | | |/ __|    | | | |  _| | |\/| |
//  | | | | |_| | (__     | |_| | |___| |  | |
//  |_| |_|\__, |\___|     \___/|_____|_|  |_|
//         |___/
//
// NYC OEM emergency alerts, via Notify NYC's live Everbridge CAP feed (see
// OEM_RSS_URL below for the full background/citations). Unlike NWS this feed
// covers everything from a subway delay to a building collapse, so we only
// ever surface an item when capIsHighUrgency() says so -- otherwise it'd be
// the noisiest thing on the display. g_oemAlert.event is "" when nothing
// currently qualifies.

static CapAlert g_oemAlert;

// --- NYC OEM emergency alerts (Notify NYC / Everbridge CAP feed) -----------
// The live feed linked from the Notify NYC homepage footer -- a genuine CAP
// (Common Alerting Protocol) feed, same vocabulary as NWS. Unlike NWS's single
// JSON GET, this is two hops: the RSS list gives recent messages, and each
// item points at a separate full CAP XML doc where severity/urgency actually
// live. NYC OEM covers everything from a subway delay to a building collapse,
// so unlike NWS we only surface it when capIsHighUrgency() says so. See
// tools/nyc_oem_test.py for how this was proven out, including the full
// source citations (OASIS CAP-feeds v1.0 wrapping spec, CAP v1.2 field spec)
// and the caveat that the CAP-document leg was verified against a synthetic
// doc, not a real one, since NYC had no active alert at test time.
#define OEM_RSS_URL     "https://feeds.everbridge.net/feeds/453003085617722/rss/rss.xml"
#define OEM_REFETCH_MS  300000        // 5 min, same cadence as NWS
// OEM re-sends every alert once per language, and translations are NOT
// reliably older/newer than the English copy in feed order -- a single alert
// seen live had 12 translations sorted ahead of the English item (13
// items total). OEM_MAX_RSS_ITEMS must comfortably cover that so the walk
// below doesn't give up before reaching English. It's cheap to scan that
// many (no HTTP per item -- see oemTitleLooksEnglish()); OEM_MAX_CAP_FETCHES
// separately bounds the expensive part (each candidate needs its own CAP doc
// HTTPS fetch), which normally fires at most once since only the English
// item's RSS title should ever pass the pre-filter.
#define OEM_MAX_RSS_ITEMS   40
#define OEM_MAX_CAP_FETCHES 6

// OEM re-sends every alert once per language (senderName "NYCEM [English]",
// "NYCEM [Spanish]", etc, all with identical severity/urgency/event) -- only
// the English one should ever reach the display. Translations aren't
// reliably older/newer than the English item in feed order, so this can't be
// skipped by position and must be checked per-item against the CAP doc.
static bool oemIsEnglish(const String &cap) {
  return xmlTag(cap, "senderName") == "NYCEM [English]";
}

// Cheap pre-filter on the RSS item's own <title>, before spending an HTTPS
// fetch on its CAP doc: OEM's English items are titled "Notify NYC - ...".
// That prefix alone isn't enough, though -- caught live on 2026-09-12, a
// "Public Pool Closure" alert's Yiddish/Urdu/Spanish/Russian/Polish/Korean
// items ALL carried the same "Notify NYC - <native text>" prefix (only a
// few, like French, happened to read as plain ASCII too), unlike a
// same-day "Basement Preparedness" alert whose translations had no prefix
// at all. Six prefixed-but-foreign items in a row burned through
// OEM_MAX_CAP_FETCHES before the real English item (or the next alert
// after it) was ever reached, so the display went blank instead of showing
// either alert. Requiring the whole title to be plain ASCII on top of the
// prefix fixes that: real English titles are ASCII, and almost every
// translation (accented Latin, Cyrillic, CJK, RTL scripts, or an em dash)
// fails it, so only ~1 stray ASCII translation (e.g. French) ever costs a
// wasted fetch instead of six. This is a convention, not a spec guarantee,
// so oemIsEnglish() above still makes the authoritative call against the
// fetched CAP doc's senderName -- this just avoids fetching a CAP doc at
// all for the items that are obviously not it.
static bool oemTitleLooksEnglish(const String &title) {
  if (!title.startsWith("Notify NYC")) return false;
  for (size_t i = 0; i < title.length(); i++) {
    if ((uint8_t)title[i] >= 0x80) return false;  // non-ASCII byte -> a translation
  }
  return true;
}

// OEM headlines are wrapped as "Notify NYC - <specific title> (NYC)"; the
// wrapper is boilerplate repeated on every alert, so strip it and scroll just
// the specific title, e.g. "Basement Preparedness - 9/13".
static String oemCleanHeadline(String h) {
  static const char PREFIX[] = "Notify NYC - ";
  static const char SUFFIX[] = " (NYC)";
  if (h.startsWith(PREFIX)) h = h.substring(strlen(PREFIX));
  if (h.endsWith(SUFFIX))   h = h.substring(0, h.length() - strlen(SUFFIX));
  return h;
}

// Per the OASIS CAP-feeds v1.0 spec, an RSS item wrapping a CAP alert points
// at the full CAP XML via <enclosure type="application/cap+xml" url="..."/>;
// some CAP-feed implementations instead put the CAP doc URL directly in
// <link>. Try enclosure first, then link -- same fallback proven out in
// tools/nyc_oem_test.py's _cap_doc_url().
static String oemCapDocUrl(const String &item) {
  int enc = item.indexOf("<enclosure");
  if (enc >= 0 && item.indexOf("cap", enc) >= 0) {
    int u = item.indexOf("url=\"", enc);
    if (u >= 0) {
      u += 5;
      int uEnd = item.indexOf('"', u);
      if (uEnd > u) return item.substring(u, uEnd);
    }
  }
  return xmlTag(item, "link");
}

static void fetchOemAlert() {
  progBegin();

  HTTPClient http;
  http.setUserAgent(USER_AGENT);
  http.setConnectTimeout(4000);
  http.setTimeout(4000);
  http.begin(OEM_RSS_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("OEM HTTP %d\n", code);
    http.end();
    progEnd('X');
    return;  // keep the last known alert; don't drop a real one on a blip
  }
  String rss = http.getString();
  http.end();

  g_oemAlert = CapAlert();

  // Walk each <item>...</item> newest-first. Most are translations of the
  // same alert (see OEM_MAX_RSS_ITEMS above) -- skip those via a free string
  // check on the RSS title before ever touching the network, so the (much
  // smaller) OEM_MAX_CAP_FETCHES budget for the expensive part -- following a
  // candidate's CAP doc link for severity/urgency, which the RSS item doesn't
  // carry -- is normally spent on just the one English item. Log every item
  // actually fetched (not just a match) so the serial monitor can tell
  // "feed's quiet" apart from "feed's format changed and this is silently
  // finding nothing" -- the two look identical otherwise.
  int pos = 0;
  int scanned = 0;
  int fetched = 0;
  for (; scanned < OEM_MAX_RSS_ITEMS; scanned++) {
    int itemStart = rss.indexOf("<item>", pos);
    if (itemStart < 0) break;
    int itemEnd = rss.indexOf("</item>", itemStart);
    if (itemEnd < 0) break;
    String item = rss.substring(itemStart, itemEnd);
    pos = itemEnd + 7;

    String title = xmlTag(item, "title");
    if (!oemTitleLooksEnglish(title)) continue;  // translation -- no HTTP spent

    if (fetched >= OEM_MAX_CAP_FETCHES) {
      Serial.println("OEM: hit OEM_MAX_CAP_FETCHES, stopping early");
      break;
    }

    String capUrl = oemCapDocUrl(item);
    if (!capUrl.length()) {
      Serial.printf("OEM item %d: \"%s\" -- no CAP doc URL found (enclosure/link)\n",
                    fetched, title.c_str());
      fetched++;
      continue;
    }

    HTTPClient capHttp;
    capHttp.setUserAgent(USER_AGENT);
    capHttp.setConnectTimeout(4000);
    capHttp.setTimeout(4000);
    capHttp.begin(capUrl);
    int capCode = capHttp.GET();
    if (capCode != HTTP_CODE_OK) {
      Serial.printf("OEM item %d: \"%s\" -- CAP doc fetch HTTP %d\n",
                    fetched, title.c_str(), capCode);
      capHttp.end();
      fetched++;
      continue;
    }
    String cap = capHttp.getString();
    capHttp.end();
    fetched++;

    CapAlert a;
    a.event     = xmlTag(cap, "event");
    a.headline  = oemCleanHeadline(xmlTag(cap, "headline"));
    a.severity  = xmlTag(cap, "severity");
    a.urgency   = xmlTag(cap, "urgency");
    a.certainty = xmlTag(cap, "certainty");
    a.category  = xmlTag(cap, "category");
    a.sent      = isoToEpoch(xmlTag(cap, "sent").c_str());
    bool english = oemIsEnglish(cap);
    bool match = english && capIsHighUrgency(a);

    Serial.printf("OEM item: event=\"%s\" headline=\"%s\" severity=\"%s\" urgency=\"%s\" certainty=\"%s\" category=\"%s\" sent=%ld %s\n",
                  a.event.c_str(), a.headline.c_str(), a.severity.c_str(),
                  a.urgency.c_str(), a.certainty.c_str(), a.category.c_str(), a.sent,
                  match ? "-> SHOWING" : (english ? "(filtered out)" : "(non-English, skipped)"));

    if (match) {
      g_oemAlert = a;
      break;  // feed is newest-first, so the first qualifying item wins
    }
  }
  if (scanned == 0) Serial.println("OEM: 0 items in RSS feed");
  else if (fetched == 0) Serial.printf("OEM: %d items, none English-titled\n", scanned);

  Serial.printf("OEM: %s\n", g_oemAlert.event.length() ? g_oemAlert.event.c_str() : "(none)");
  progEnd(g_oemAlert.event.length() ? '*' : '0');
}

// OEM alerts can sit in the feed for days. Age the current one from its CAP
// <sent> time: past OEM_HALF_AFTER_S it shows every other cycle, past
// OEM_MAX_SHOW_S not at all. If <sent> is missing, fall back to when this
// device first showed it (keyed by headline + event, RAM only).
#define OEM_HALF_AFTER_S (12L * 3600)
#define OEM_MAX_SHOW_S   (24L * 3600)

static bool oemShouldShow(long now) {
  if (!g_oemAlert.event.length()) return false;
  if (now < CLOCK_VALID) return true;  // no clock -> can't age it

  static String seenKey;
  static long firstShown = 0;
  static bool skipNext = false;

  String key = g_oemAlert.headline + "|" + g_oemAlert.event;
  if (key != seenKey) {
    seenKey    = key;
    firstShown = now;
    skipNext   = false;
  }

  long age = now - (g_oemAlert.sent ? g_oemAlert.sent : firstShown);
  if (age > OEM_MAX_SHOW_S) return false;
  if (age > OEM_HALF_AFTER_S) {
    skipNext = !skipNext;
    return !skipNext;  // alternates: skip, show, skip, ...
  }
  return true;
}

// "25M AGO" / "13H AGO" since the alert's CAP <sent>; "" if unknown.
static String oemAgeText(long now) {
  if (!g_oemAlert.sent || now < CLOCK_VALID) return "";
  long age = now - g_oemAlert.sent;
  if (age < 0) age = 0;
  if (age < 3600) return String(age / 60) + "M AGO";
  return String(age / 3600) + "H AGO";
}

// Show headline, not event: OEM's CAP event is always the generic SAME code
// name "Civil Emergency Message" regardless of what's actually going on,
// unlike NWS where event is already specific ("Flood Watch" etc). headline is
// where OEM puts the actual "what" (e.g. "Basement Preparedness - 9/13",
// already stripped of its "Notify NYC - ... (NYC)" wrapper by
// oemCleanHeadline()). Fall back to event only if headline is somehow empty
// (malformed CAP doc). Source tag is "OEM" plus the CAP <category> (e.g. "OEM
// GEO") rather than a bare "NYC OEM", since category is now the thing that
// decides whether an OEM alert qualifies at all (see capIsHighUrgency()) --
// showing it lets you tell at a glance which bucket tripped the filter.
static bool showOemAlert(long nowEpoch) {
  if (!oemShouldShow(nowEpoch)) return false;  // aged out / halved
  String oemSource = g_oemAlert.category.length()
                        ? "OEM " + g_oemAlert.category
                        : String("OEM");
  oemSource.toUpperCase();
  showAlert(oemSource.c_str(), g_oemAlert.headline.length() ? g_oemAlert.headline : g_oemAlert.event);
  String age = oemAgeText(nowEpoch);
  if (age.length()) showFadeFrame(center8(age), 1500);
  return true;
}

const Feed oemAlertFeed = {"oem alert", showOemAlert, [] { return g_oemAlert.event.length() > 0; }, fetchOemAlert, OEM_REFETCH_MS};

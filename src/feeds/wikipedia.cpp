#include "feeds/feed.h"

// __        ___ _    _                _ _
// \ \      / (_) | _(_)_ __   ___  __| (_) __ _
//  \ \ /\ / /| | |/ / | '_ \ / _ \/ _` | |/ _` |
//   \ V  V / | |   <| | |_) |  __/ (_| | | (_| |
//    \_/\_/  |_|_|\_\_| .__/ \___|\__,_|_|\__,_|
//                     |_|
//
// Yesterday's most-read English Wikipedia article, from Wikimedia's pageviews
// API: free, no key, but 55 KB, so only the top of it is read.
#define WIKI_URL_BASE   "https://wikimedia.org/api/rest_v1/metrics/pageviews/top/en.wikipedia/all-access/"
#define WIKI_REFETCH_MS 10800000  // 3h
#define WIKI_MAX_BYTES  2500      // the top 30 or so

static String g_wikiTitle;
static long   g_wikiViews = 0;

static void fetchWiki() {
  time_t now = time(nullptr);
  if (now < CLOCK_VALID) return;
  String body;
  for (int back = 1; back <= 2 && !body.length(); back++) {  // yesterday's can be late
    time_t day = now - back * 86400L;
    struct tm t;
    gmtime_r(&day, &t);
    char date[16];
    strftime(date, sizeof(date), "%Y/%m/%d", &t);
    progBegin();
    httpGetHead("WIKI", String(WIKI_URL_BASE) + date, WIKI_MAX_BYTES, body);
    progEnd(body.length() ? '*' : 'X');
  }
  // {"article":"Lee_Majors","views":385034,"rank":4}, most-read first
  const String KEY = "\"article\":\"", VIEWS = "\",\"views\":";
  for (int at = body.indexOf(KEY); at >= 0; at = body.indexOf(KEY, at)) {
    at += KEY.length();
    int end = body.indexOf(VIEWS, at);
    if (end < 0) break;
    String title = body.substring(at, end);
    if (title == "Main_Page" || title.startsWith("Special:") || title.startsWith("Wikipedia:") ||
        title.startsWith("Portal:") || title.startsWith("Deaths_in_") ||
        title.startsWith(".")) continue;  // ".xxx" is up there every day
    title.replace('_', ' ');
    title.replace("\\\"", "\"");
    g_wikiTitle = asciiFold(title);
    g_wikiViews = atol(body.c_str() + end + VIEWS.length());
    break;
  }
  Serial.printf("WIKI: %s %ld\n", g_wikiTitle.c_str(), g_wikiViews);
}

// WIKI TOP, the article, "385K HITS".
static bool showWiki(long) {
  if (!g_wikiTitle.length()) return false;
  showHeader("WIKI TOP");
  showFadeFrame(g_wikiTitle, 2000);
  showFadeFrame(String(g_wikiViews / 1000) + "K HITS", 1500);
  return true;
}

const Feed wikipediaFeed = {"wiki", showWiki, [] { return g_wikiTitle.length() > 0; }, fetchWiki, WIKI_REFETCH_MS};

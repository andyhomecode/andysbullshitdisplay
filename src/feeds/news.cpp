#include "feeds/feed.h"

//  _   _ ____  ____
// | \ | |  _ \|  _ \
// |  \| | |_) | |_) |
// | |\  |  __/|  _ <
// |_| \_|_|   |_| \_\
//
// NPR headlines, scraped from text.npr.org -- NPR's text-only site, ~6 KB,
// listed in homepage order (unlike the RSS feeds, which are newest-first and
// mix in the Up First newsletter and Spanish-language stories). Each
// headline is an <a class="topic-title">; we keep the first NEWS_MAX and
// show a random one each time.
#define NEWS_URL         "https://text.npr.org/"
#define NEWS_REFETCH_MS  900000     // 15 min
#define NEWS_MAX         10

static String g_news[NEWS_MAX];
static int    g_newsCount = 0;

static void fetchNews() {
  String page;
  if (!fetchText({"NEWS", NEWS_URL}, page)) return;

  int n = 0;
  int at = 0;
  while (n < NEWS_MAX) {
    at = page.indexOf("class=\"topic-title\"", at);
    if (at < 0) break;
    int start = page.indexOf('>', at) + 1;
    int end   = page.indexOf("</a>", start);
    if (start <= 0 || end < 0) break;
    String h = asciiFold(page.substring(start, end));
    if (h.length()) g_news[n++] = h;
    at = end;
  }
  if (n) g_newsCount = n;  // a bad scrape keeps the last good batch
  Serial.printf("NEWS: %d headlines\n", n);
}

// NEWS pulses in and out (fade, like the 8-ball intro -- it's not an alert,
// so no blink), then one random headline scrolls.
static bool showNews(long) {
  if (!g_newsCount) return false;
  slideIn(center8("NEWS"));
  for (int i = 0; i < 2; i++) {
    fadeBrightnessBoth(BRIGHT_FULL, 30);
    fadeBrightnessBoth(0, 30);
  }
  showFadeFrame(g_news[random(g_newsCount)], 2500);
  return true;
}

const Feed newsFeed = {"news", showNews, [] { return g_newsCount > 0; }, fetchNews, NEWS_REFETCH_MS};

#include "feeds/feed.h"

// __        __            _
// \ \      / /__  _ __ __| |
//  \ \ /\ / / _ \| '__/ _` |
//   \ V  V / (_) | | | (_| |
//    \_/\_/ \___/|_|  \__,_|
//
// Merriam-Webster's word of the day, from their RSS feed. The whole feed is
// ~50 KB (ten days of entries with examples and etymology), but today's word
// and its one-line definition are in the first ~2 KB, so we read only until
// "See the entry" -- the link right after the definition -- and hang up.
#define WOTD_URL        "https://www.merriam-webster.com/wotd/feed/rss2"
#define WOTD_REFETCH_MS 21600000      // 6h
#define WOTD_MAX_BYTES  8000          // give up if the marker never shows

struct WordOfDay {
  String word;  // "slew"
  String pos;   // "noun"
  String def;   // "Slew is an informal word for a large number of people or things."
  bool   valid = false;
};
static WordOfDay g_word;

static void fetchWord() {
  String buf;
  buf.reserve(WOTD_MAX_BYTES);
  bool ok = fetchChunks({"WOTD", WOTD_URL}, WOTD_MAX_BYTES, [&](const char *chunk) {
    buf += chunk;
    return buf.indexOf("See the entry") < 0;
  });
  if (!ok) return;

  // <item><title><![CDATA[slew]]></title> ... <em>noun</em><br /> <p>definition</p>
  int item = buf.indexOf("<item>");
  int t0   = item < 0 ? -1 : buf.indexOf("<![CDATA[", item);
  int t1   = t0 < 0 ? -1 : buf.indexOf("]]>", t0);
  int br   = t1 < 0 ? -1 : buf.indexOf("<br />", t1);
  int em1  = br < 0 ? -1 : buf.lastIndexOf("</em>", br);
  int em0  = em1 < 0 ? -1 : buf.lastIndexOf("<em>", em1);
  int p0   = br < 0 ? -1 : buf.indexOf("<p>", br);
  int p1   = p0 < 0 ? -1 : buf.indexOf("</p>", p0);
  if (p1 < 0 || em0 < t1) {
    Serial.println("WOTD: couldn't find today's entry");
    return;
  }
  g_word.word  = stripTags(buf.substring(t0 + 9, t1));
  g_word.word.toUpperCase();  // easier to read than lowercase on 14 segments
  g_word.pos   = stripTags(buf.substring(em0 + 4, em1));
  g_word.def   = firstSentence(stripTags(buf.substring(p0 + 3, p1)));
  g_word.valid = g_word.word.length() && g_word.def.length();
  Serial.printf("WOTD: %s (%s)\n", g_word.word.c_str(), g_word.pos.c_str());
}

// Word, the word, its part of speech, then the definition.
static bool showWord(long) {
  if (!g_word.valid) return false;
  showHeader("Word");
  showFadeFrame(g_word.word, 1800);
  if (g_word.pos.length()) showFrame(g_word.pos, 1300);
  showFadeFrame(g_word.def, 2000);
  return true;
}

const Feed wordFeed = {"word", showWord, [] { return g_word.valid; }, fetchWord, WOTD_REFETCH_MS};

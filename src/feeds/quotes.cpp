#include "feeds/feed.h"

//   ___              _
//  / _ \ _   _  ___ | |_ ___  ___
// | | | | | | |/ _ \| __/ _ \/ __|
// | |_| | |_| | (_) | ||  __/\__ \
//  \__\_\\__,_|\___/ \__\___||___/
//
// S&P 500, USD/JPY and Bitcoin, via Yahoo Finance's chart endpoint -- free
// and keyless, but undocumented (the one behind their own site), so it could
// start refusing us or change shape without notice. Live during market hours;
// otherwise it's the last close and that day's change. The change is computed
// from chartPreviousClose rather than read from Yahoo's own change fields, so
// it only depends on the two numbers.
#define QUOTE_URL_BASE   "https://query1.finance.yahoo.com/v8/finance/chart/"
#define QUOTE_REFETCH_MS 300000      // 5 min

struct Quote {
  const char *label;     // header frame
  const char *symbol;    // Yahoo symbol, URL-encoded
  int         decimals;  // for the level and point change
  float       bigPct;    // |change| at/above this -> the whole thing blinks
  float       price;     // the rest is the cache, zeroed as a global
  float       prevClose;
  bool        valid;
};
static Quote g_spx = {"STOCKS",  "%5EGSPC", 2, 2.0f};
static Quote g_yen = {"YEN",     "JPY%3DX", 2, 1.0f};   // yen per dollar
static Quote g_btc = {"BITCOIN", "BTC-USD", 0, 5.0f};

static void fetchQuote(Quote &q) {
  progBegin();
  String payload;
  if (!httpGet(q.label, String(QUOTE_URL_BASE) + q.symbol + "?interval=1d&range=1d", payload)) {
    progEnd('X');
    return;
  }

  JsonDocument filter;
  filter["chart"]["result"][0]["meta"]["regularMarketPrice"] = true;
  filter["chart"]["result"][0]["meta"]["chartPreviousClose"] = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, DeserializationOption::Filter(filter))) {
    Serial.printf("%s JSON parse error\n", q.label);
    progEnd('X');
    return;
  }

  JsonObject meta = doc["chart"]["result"][0]["meta"];
  float price = meta["regularMarketPrice"] | 0.0f;
  float prev  = meta["chartPreviousClose"] | 0.0f;
  if (price > 0 && prev > 0) {  // a bad fetch keeps the last good quote
    q.price     = price;
    q.prevClose = prev;
    q.valid     = true;
  }
  Serial.printf("%s: %.2f (prev %.2f)\n", q.label, price, prev);
  progEnd(price > 0 && prev > 0 ? '*' : '0');
}

// The label, the level, the point change, the percent change, then the level
// again to finish on. A move of q.bigPct or more either way blinks the whole
// sequence.
static bool showQuote(const Quote &q) {
  if (!q.valid) return false;
  float chg = q.price - q.prevClose;
  float pct = chg / q.prevClose * 100.0f;
  bool  big = fabsf(pct) >= q.bigPct;

  char price[16], pts[16], pctTxt[16];
  snprintf(price,  sizeof(price),  "%.*f", q.decimals, q.price);
  snprintf(pts,    sizeof(pts),    "%+.*f", q.decimals, chg);
  snprintf(pctTxt, sizeof(pctTxt), "%+.2f%%", pct);

  if (big) blink(true);
  showHeader(center8(q.label));
  showFrame(price,  1800);
  showFrame(pts,    1500);
  showFrame(pctTxt, 1500);
  showFrame(price,  1500);
  if (big) blink(false);
  return true;
}

static void fetchStocks()     { fetchQuote(g_spx); }
static void fetchYen()        { fetchQuote(g_yen); }
static void fetchBitcoin()    { fetchQuote(g_btc); }
static bool showStocks(long)  { return showQuote(g_spx); }
static bool showYen(long)     { return showQuote(g_yen); }
static bool showBitcoin(long) { return showQuote(g_btc); }

const Feed stocksFeed = {"stocks", showStocks, [] { return g_spx.valid; }, fetchStocks, QUOTE_REFETCH_MS};
const Feed yenFeed = {"yen", showYen, [] { return g_yen.valid; }, fetchYen, QUOTE_REFETCH_MS};
const Feed bitcoinFeed = {"bitcoin", showBitcoin, [] { return g_btc.valid; }, fetchBitcoin, QUOTE_REFETCH_MS};

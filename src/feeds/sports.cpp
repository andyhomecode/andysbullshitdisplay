#include "feeds/feed.h"

//  ____                   _
// / ___| _ __   ___  _ __| |_ ___
// \___ \| '_ \ / _ \| '__| __/ __|
//  ___) | |_) | (_) | |  | |_\__ \
// |____/| .__/ \___/|_|   \__|___/
//       |_|
//
// Next (or just-finished, or in-progress) game for each of TEAMS, from
// ESPN's team endpoint -- free, no key, but unofficial. Each team's page is
// 7-33 KB, with the game we want ("nextEvent") near the end, so:
//  - only one team is refreshed per fetchSports() call: a team that's
//    mid-game first (once a minute), otherwise the stalest one
//  - the body is read off the stream: skip to "nextEvent", parse just that
//    array through a filter, hang up
// A team shows only while its game is live, finished within SPORTS_RECENT_S,
// or starting within SPORTS_SOON_S -- so off-season teams just drop out.
#define ESPN_URL_BASE          "https://site.api.espn.com/apis/site/v2/sports/"
#define SPORTS_REFETCH_MS      1800000        // per team, when it isn't playing
#define SPORTS_LIVE_REFETCH_MS 60000          // a team that's mid-game
#define SPORTS_RECENT_S        (36L * 3600)   // keep showing a final this long after the start
#define SPORTS_SOON_S          (72L * 3600)   // show an upcoming game this far ahead

struct Game {           // a team's latest, one per TEAMS entry
  char          state;  // 'p' upcoming, 'i' in progress, 'f' final, 0 nothing
  long          start;  // UTC
  bool          home;
  String        opp, usScore, oppScore;
  String        detail; // ESPN's short status: "Bot 7th", "Q3 5:21"
  bool          won, lost;
  bool          fetched;
  unsigned long fetchedMs;
};
#define NUM_TEAMS (sizeof(TEAMS) / sizeof(TEAMS[0]))
static Game g_games[NUM_TEAMS];

// ESPN's game times are "2026-09-27T17:05Z" -- no seconds, which
// isoToEpoch() wants.
static long espnTimeToEpoch(const char *iso) {
  long t = isoToEpoch(iso);
  if (t) return t;
  int Y, Mo, D, h, m;
  if (sscanf(iso, "%d-%d-%dT%d:%d", &Y, &Mo, &D, &h, &m) < 5) return 0;
  return daysFromCivil(Y, Mo, D) * 86400L + h * 3600L + m * 60L;
}

static void fetchTeam(size_t i) {
  const Team &team = TEAMS[i];
  Game &t = g_games[i];
  t.fetched   = true;
  t.fetchedMs = millis();

  JsonDocument filter;
  filter[0]["date"] = true;
  JsonObject fc = filter[0]["competitions"][0].to<JsonObject>();
  fc["status"]["type"]["state"]       = true;
  fc["status"]["type"]["shortDetail"] = true;
  fc["competitors"][0]["homeAway"]             = true;
  fc["competitors"][0]["winner"]               = true;
  fc["competitors"][0]["score"]                = true;
  fc["competitors"][0]["team"]["abbreviation"] = true;

  JsonDocument doc;  // parses just the nextEvent array, then stops reading
  HttpRequest req(team.label, String(ESPN_URL_BASE) + team.path, 8000);
  if (!fetchBigJson(req, doc, filter, "\"nextEvent\":")) return;

  t.state = 0;
  JsonObject ev = doc[0];
  if (ev.isNull()) {  // nothing scheduled -- off-season
    Serial.printf("SPORTS %s: no game\n", team.label);
    return;
  }
  JsonObject comp  = ev["competitions"][0];
  String     state = comp["status"]["type"]["state"] | "";
  for (JsonObject c : comp["competitors"].as<JsonArray>()) {
    JsonVariant sc    = c["score"];  // {"displayValue":"6"} here, a bare string elsewhere
    String      score = sc.is<JsonObject>() ? String(sc["displayValue"] | "") : String(sc | "");
    if (String(c["team"]["abbreviation"] | "") == team.abbr) {
      t.home    = String(c["homeAway"] | "") == "home";
      t.usScore = score;
      t.won     = c["winner"] | false;
    } else {
      t.opp      = String(c["team"]["abbreviation"] | "");
      t.oppScore = score;
      t.lost     = c["winner"] | false;
    }
  }
  t.detail = String(comp["status"]["type"]["shortDetail"] | "");
  t.start  = espnTimeToEpoch(ev["date"] | "");
  t.state  = state == "pre" ? 'p' : state == "in" ? 'i' : state == "post" ? 'f' : 0;
  Serial.printf("SPORTS %s: %c %s %s-%s %s\n", team.label, t.state ? t.state : '-',
                t.opp.c_str(), t.usScore.c_str(), t.oppScore.c_str(), t.detail.c_str());
}

// Refreshes one team: a live game first, else whichever is most overdue.
static void fetchSports() {
  int pick = -1;
  for (size_t i = 0; i < NUM_TEAMS && pick < 0; i++) {
    const Game &t = g_games[i];
    if (t.state == 'i' && millis() - t.fetchedMs >= SPORTS_LIVE_REFETCH_MS) pick = i;
  }
  if (pick < 0) {
    for (size_t i = 0; i < NUM_TEAMS; i++) {
      const Game &t = g_games[i];
      if (t.fetched && millis() - t.fetchedMs < SPORTS_REFETCH_MS) continue;
      if (pick < 0 || (g_games[pick].fetched && (!t.fetched || t.fetchedMs < g_games[pick].fetchedMs))) pick = i;
    }
  }
  if (pick >= 0) fetchTeam(pick);
}

static bool teamIsNews(const Game &t, long now) {
  if (t.state == 'i') return true;
  if (now < CLOCK_VALID) return false;
  if (t.state == 'f') return now - t.start < SPORTS_RECENT_S;
  if (t.state == 'p') return t.start - now < SPORTS_SOON_S;
  return false;
}

static bool hasSports() {
  long now = (long)time(nullptr);
  for (const Game &t : g_games)
    if (teamIsNews(t, now)) return true;
  return false;
}

// One random team with a game worth mentioning:
//   final:    METS / L 4-6 / @ WSH
//   live:     METS / 4-6 / @ WSH / Bot 7th
//   upcoming: KNICKS / @ PHI / Mon 7-00pm
static bool showSports(long nowEpoch) {
  int live[NUM_TEAMS], n = 0;
  for (size_t i = 0; i < NUM_TEAMS; i++)
    if (teamIsNews(g_games[i], nowEpoch)) live[n++] = i;
  if (!n) return false;
  int i = live[random(n)];
  const Team &team = TEAMS[i];
  const Game &t = g_games[i];

  String vs = (t.home ? "vs " : "@ ") + t.opp;
  showHeader(team.label);
  if (t.state == 'p') {
    showFrame(vs, 1500);
    time_t a = (time_t)t.start, b = (time_t)nowEpoch;
    struct tm ta, tb;
    localtime_r(&a, &ta);
    localtime_r(&b, &tb);
    long d = daysFromCivil(ta.tm_year + 1900, ta.tm_mon + 1, ta.tm_mday) -
             daysFromCivil(tb.tm_year + 1900, tb.tm_mon + 1, tb.tm_mday);
    static const char *const DOW[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    String day = d <= 0 ? "Today" : d == 1 ? "Tmrw" : DOW[ta.tm_wday];
    showFadeFrame(day + " " + hhmmAmPm(t.start), 1500);
  } else if (t.state == 'i') {
    showFrame(t.usScore + "-" + t.oppScore, 1500);
    showFrame(vs, 1300);
    if (t.detail.length()) showFadeFrame(t.detail, 1500);
  } else {
    String result = t.won ? "W " : t.lost ? "L " : "T ";
    showFrame(result + t.usScore + "-" + t.oppScore, 1800);
    showFrame(vs, 1300);
  }
  return true;
}

const Feed sportsFeed = {"sports", showSports, hasSports, fetchSports, 0};

#include "feeds/feed.h"
#include "feeds/cap.h"

//        _    __
//  _ __ | |_ / _|_   _
// | '_ \| __| |_| | | |
// | | | | |_|  _| |_| |
// |_| |_|\__|_|  \__, |
//                |___/
//
// The latest message posted to our ntfy.sh topic:
//   curl -d "Dinner's ready" ntfy.sh/<topic>
// since=latest returns just that one as a line of JSON, or an empty 200 once
// it has expired (ntfy keeps them 12h). Anyone who knows the topic can post,
// so the length is capped to keep one message from hogging the display.
//
// Priority 5 (-H "Priority: urgent") shows as a blinking alert for an hour
// instead. Those get their own query, so a newer ordinary message can't hide
// one.
#define NTFY_URL_BASE   "https://ntfy.sh/"
#define NTFY_REFETCH_MS 15000          // shorter than a cycle, so fresh every cycle
#define NTFY_URGENT     5              // ntfy's top priority, "urgent" or "max"
#define NTFY_MAX_CHARS  160

struct NtfyMessage {
  String title;     // optional
  String text;      // "" when there's nothing to show
  long   sent = 0;  // UTC epoch
  int    priority = 3;

  bool showing(long now, long maxAge) const { return text.length() && now - sent <= maxAge; }
};
static NtfyMessage g_ntfy;        // the latest, whatever its priority
static NtfyMessage g_ntfyUrgent;  // the latest urgent one

// Printable ASCII on one line, cut to NTFY_MAX_CHARS.
static String ntfyClean(const char *raw) {
  String s = asciiFold(raw);
  for (unsigned int i = 0; i < s.length(); i++)
    if ((uint8_t)s[i] < ' ') s.setCharAt(i, ' ');
  if (s.length() > NTFY_MAX_CHARS) s = s.substring(0, NTFY_MAX_CHARS - 3) + "...";
  return s;
}

// The newest message matching `query` into `out`, blank if there isn't one. A
// failed fetch leaves `out` alone.
static void fetchNtfyQuery(const String &query, NtfyMessage &out) {
  progBegin();
  String body;
  if (!httpGet("NTFY", NTFY_URL_BASE NTFY_TOPIC "/json?poll=1&" + query, body)) {
    progEnd('X');
    return;
  }
  NtfyMessage m;
  body.trim();
  if (body.length()) {
    JsonDocument doc;  // one message per line, oldest first
    DeserializationError err = deserializeJson(doc, body.substring(body.lastIndexOf('\n') + 1));
    if (err) {
      Serial.printf("NTFY JSON: %s\n", err.c_str());
      progEnd('X');
      return;
    }
    if (doc["event"] == "message") {
      m.title    = ntfyClean(doc["title"] | "");
      m.text     = ntfyClean(doc["message"] | "");
      m.sent     = doc["time"] | 0L;
      m.priority = doc["priority"] | 3;  // left out when it's the default
    }
  }
  out = m;
  Serial.printf("NTFY: [%d] %s / %s\n", m.priority, m.title.c_str(), m.text.c_str());
  progEnd(m.text.length() ? '*' : '0');
}

static void fetchNtfy() {
  if (NTFY_TOPIC[0] == '\0') return;
  fetchNtfyQuery("since=latest", g_ntfy);
  fetchNtfyQuery("since=" + String(NTFY_URGENT_S) + "s&priority=" + String(NTFY_URGENT), g_ntfyUrgent);
}

// A blinking URGENT, then the title and text in one line.
static bool showNtfyUrgent(long nowEpoch) {
  const NtfyMessage &m = g_ntfyUrgent;
  if (!m.showing(nowEpoch, NTFY_URGENT_S)) return false;
  showAlert(center8("URGENT").c_str(), m.title.length() ? m.title + " - " + m.text : m.text);
  return true;
}

// MESSAGE, then the title if it has one, then the text.
static bool showNtfy(long nowEpoch) {
  const NtfyMessage &m = g_ntfy;
  if (m.priority >= NTFY_URGENT || !m.showing(nowEpoch, NTFY_SHOW_S)) return false;
  showHeader(center8("MESSAGE"));
  if (m.title.length()) showFadeFrame(m.title, 1500);
  showFadeFrame(m.text, 2500);
  return true;
}

const Feed ntfyUrgentFeed = {"ntfy urgent", showNtfyUrgent, nullptr, fetchNtfy, NTFY_REFETCH_MS};
const Feed ntfyFeed = {"ntfy", showNtfy, nullptr, nullptr, 0  /* ntfyUrgentFeed fetches for both */};

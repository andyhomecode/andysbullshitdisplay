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
//
// Deleting a message (tools/cleartopic.sh) doesn't take it out of the replies,
// it adds a message_delete event further down with the same sequence_id.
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

// The newest message of at least `minPriority` matching `query` into `out`,
// blank if there isn't one or it's been deleted. A failed fetch leaves `out`
// alone.
static void fetchNtfyQuery(const String &query, int minPriority, NtfyMessage &out) {
  String body;
  if (!fetchText({"NTFY", NTFY_URL_BASE NTFY_TOPIC "/json?poll=1&" + query}, body)) return;
  NtfyMessage m;
  String seen = " ";  // ids we've had the last word on
  body.trim();
  while (body.length()) {  // one event per line, oldest first, so from the bottom up
    int start = body.lastIndexOf('\n') + 1;
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body.substring(start));
    if (err) {
      Serial.printf("NTFY JSON: %s\n", err.c_str());
      return;
    }
    body.remove(start);
    body.trim();

    bool message = doc["event"] == "message";
    if (!message && doc["event"] != "message_delete") continue;
    const char *id = doc["sequence_id"] | (doc["id"] | "");  // plain messages only have an id
    if (seen.indexOf(" " + String(id) + " ") >= 0) continue;
    seen += String(id) + " ";

    int priority = doc["priority"] | 3;  // left out when it's the default
    if (!message || priority < minPriority) continue;
    m.title    = ntfyClean(doc["title"] | "");
    m.text     = ntfyClean(doc["message"] | "");
    m.sent     = doc["time"] | 0L;
    m.priority = priority;
    break;
  }
  out = m;
  Serial.printf("NTFY: [%d] %s / %s\n", m.priority, m.title.c_str(), m.text.c_str());
}

static void fetchNtfy() {
  if (NTFY_TOPIC[0] == '\0') return;
  fetchNtfyQuery("since=latest", 1, g_ntfy);
  // Not &priority=5: that leaves out the message_delete events
  fetchNtfyQuery("since=" + String(NTFY_URGENT_S) + "s", NTFY_URGENT, g_ntfyUrgent);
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

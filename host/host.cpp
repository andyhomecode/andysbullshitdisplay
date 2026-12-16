// The fake hardware: a clock, eight columns of LEDs, and the network.
#include "host.h"
#include <Adafruit_LEDBackpack.h>
#include <HTTPClient.h>
#include <WiFiUdp.h>
#include <dirent.h>
#include <fstream>
#include <map>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>
#include "config.h"
#include "display/glyphs.h"
#include "font14seg.h"

HostDraw   g_hostDraw = DRAW_LIST;
HostNet    g_hostNet = NET_LIVE;
String     g_hostNetDir;
bool       g_hostLog = false;
String     g_hostSonosIp;
String     g_hostFeed;
HostSerial Serial;
HostEsp    ESP;

void HostSerial::printf(const char *fmt, ...) {
  if (!g_hostLog) return;
  fflush(stdout);  // keep the log between the frames, not inside them
  va_list args;
  va_start(args, fmt);
  vfprintf(stderr, fmt, args);
  va_end(args);
}

void HostEsp::restart() {
  hostFinishFrame();
  puts("*** The display would restart here.");
  exit(3);
}

// --- Random ------------------------------------------------------------------
// Its own generator, so the same --seed gives the same run on any machine.
static uint32_t g_seed = 1;

void randomSeed(unsigned long seed) { g_seed = seed ? seed : 1; }

long random(long howBig) {
  if (howBig <= 0) return 0;
  g_seed ^= g_seed << 13;
  g_seed ^= g_seed >> 17;
  g_seed ^= g_seed << 5;
  return g_seed % howBig;
}

long random(long from, long to) { return from >= to ? from : from + random(to - from); }

// --- Clock -------------------------------------------------------------------
extern "C" long g_hostEpoch;  // clock.c
static unsigned long g_millis = 0, g_bootEpoch = 0;

void hostSetEpoch(long epoch) {
  g_bootEpoch = epoch - g_millis / 1000;
  g_hostEpoch = epoch;
}

unsigned long millis() { return g_millis; }

static void held(unsigned long ms);

void delay(unsigned long ms) {
  g_millis += ms;
  g_hostEpoch = g_bootEpoch + g_millis / 1000;
  held(ms);
  if (g_hostDraw == DRAW_PLAY) usleep(ms * 1000);
}

// --- LEDs --------------------------------------------------------------------
static uint16_t g_segs[8];       // what's lit right now
static bool     g_blinking = false;

// The last few characters looked up, newest last. Some share a pattern (F and
// f, 1 and !), so this is how a frame is read back as what was meant.
struct Lookup { char c; uint16_t segs; };
static Lookup g_lookups[8];

void Adafruit_AlphaNum4::writeDigitAscii(uint8_t col, uint8_t c, bool dot) {
  displaybuffer[col] = c < 128 ? alphafonttable[c] : 0;
  memmove(g_lookups, g_lookups + 1, 7 * sizeof(Lookup));
  g_lookups[7] = {(char)c, displaybuffer[col]};
  if (dot) displaybuffer[col] |= ALPHANUM_SEG_DP;
}

void Adafruit_AlphaNum4::setBrightness(uint8_t) {}
void Adafruit_AlphaNum4::blinkRate(uint8_t rate) { g_blinking = rate != HT16K33_BLINK_OFF; }

// Segments -> five rows of text.
//    ---     A
//   |\|/|    F H J K B
//    - -     G1 G2
//   |/|\|    E L M N C
//    --- .   D DP
static void drawBig() {
  for (int row = 0; row < 5; row++) {
    String line = "  ";
    for (int i = 0; i < 8; i++) {
      uint16_t s = g_segs[i];
      auto on = [s](uint16_t seg, char c) { return s & seg ? c : ' '; };
      char a = on(ALPHANUM_SEG_A, '-'), d = on(ALPHANUM_SEG_D, '-');
      const char rows[5][7] = {
        {' ', a, a, a, ' ', ' ', 0},
        {on(ALPHANUM_SEG_F, '|'), on(ALPHANUM_SEG_H, '\\'), on(ALPHANUM_SEG_J, '|'),
         on(ALPHANUM_SEG_K, '/'), on(ALPHANUM_SEG_B, '|'), ' ', 0},
        {' ', on(ALPHANUM_SEG_G1, '-'), ' ', on(ALPHANUM_SEG_G2, '-'), ' ', ' ', 0},
        {on(ALPHANUM_SEG_E, '|'), on(ALPHANUM_SEG_L, '/'), on(ALPHANUM_SEG_M, '|'),
         on(ALPHANUM_SEG_N, '\\'), on(ALPHANUM_SEG_C, '|'), ' ', 0},
        {' ', d, d, d, ' ', on(ALPHANUM_SEG_DP, '.'), 0},
      };
      line += String(rows[row]) + " ";
    }
    printf("%s\n", line.c_str());
  }
}

// What g_segs spells, a string per column. Custom glyphs get a lookalike, and
// half-drawn characters a smudge.
static void readFrame(String out[8]) {
  static std::map<uint16_t, String> chars;
  if (chars.empty()) {
    const char *custom[][2] = {
      {"\x01", "↓"}, {"\x02", "↑"}, {"\x03", "‾"}, {"\x04", "ō"}, {"\x05", "(o"}, {"\x06", "Y"},
      {"\x07", "o)"}, {"\x08", "▯"},
      {"\x10", "▐"}, {"\x11", "▜"}, {"\x12", "█"}, {"\x13", "▛"}, {"\x14", "▌"},
    };
    Lookup saved[8];  // glyphFor() below adds to the list
    memcpy(saved, g_lookups, sizeof(saved));
    for (char c = '0'; c <= 'z'; c++) if (isDigit(c) || isAlpha(c)) chars.insert({glyphFor(c), String(c)});
    for (char c = ' '; c < 127; c++) chars.insert({glyphFor(c), String(c)});
    for (auto &g : custom) chars.insert({glyphFor(g[0][0]), g[1]});
    memcpy(g_lookups, saved, sizeof(saved));
  }
  int newest = 7;
  for (int i = 7; i >= 0; i--) {
    uint16_t segs = g_segs[i] & ~ALPHANUM_SEG_DP;
    bool dot = g_segs[i] & ALPHANUM_SEG_DP;
    if (g_lookups[newest].c && g_lookups[newest].segs == g_segs[i]) {
      out[i] = String(g_lookups[newest--].c);  // '.' itself included
      continue;
    }
    if (g_lookups[newest].c && segs && g_lookups[newest].segs == segs) {
      out[i] = String(g_lookups[newest--].c);
    } else {
      auto c = chars.find(segs);
      out[i] = c == chars.end() ? String("▒") : c->second;
    }
    if (dot) out[i] = segs ? out[i] + "." : String(".");
  }
}

// The line being built up: a frame, plus whatever scrolls in after it.
static uint16_t      g_lineSegs[8];
static String        g_line;
static unsigned long g_lineMs = 0;
static bool          g_lineBlinks = false;

void hostFinishFrame() {
  const unsigned long FLASH_MS = 200;  // a transition's odd long step, not a frame
  if (g_hostDraw != DRAW_PLAY && g_lineMs >= FLASH_MS) {
    printf("  %5.1fs  |%s|%s\n", g_lineMs / 1000.0, g_line.c_str(), g_lineBlinks ? "  (blinking)" : "");
    if (g_hostDraw == DRAW_BIG) {
      uint16_t now[8];
      memcpy(now, g_segs, sizeof(now));
      memcpy(g_segs, g_lineSegs, sizeof(now));
      drawBig();
      memcpy(g_segs, now, sizeof(now));
    }
  }
  g_line = "";
  g_lineMs = 0;
}

// A delay with g_segs lit. Anything shorter than a marquee step is mid-animation.
static void held(unsigned long ms) {
  const unsigned long READABLE_MS = 100;
  bool same = memcmp(g_segs, g_lineSegs, sizeof(g_segs)) == 0;
  if (g_lineMs && same && g_lineBlinks == g_blinking) {
    g_lineMs += ms;
    return;
  }
  if (ms < READABLE_MS) return;
  bool scrolled = g_lineMs && memcmp(g_segs, g_lineSegs + 1, 7 * sizeof(g_segs[0])) == 0;
  String text[8];
  readFrame(text);
  if (!scrolled) {
    hostFinishFrame();
    for (const String &t : text) g_line += t;
    g_lineBlinks = g_blinking;
  } else {
    g_line += text[7];
  }
  memcpy(g_lineSegs, g_segs, sizeof(g_segs));
  g_lineMs += ms;
}

void Adafruit_AlphaNum4::writeDisplay() {
  memcpy(g_segs + (address == DISPLAY_LEFT_ADDR ? 0 : 4), displaybuffer, 4 * sizeof(uint16_t));
  if (g_hostDraw != DRAW_PLAY || address == DISPLAY_LEFT_ADDR) return;  // the right half comes last
  static bool drawn = false;
  if (drawn) printf("\033[5A");
  drawn = true;
  drawBig();
  fflush(stdout);
}

// --- Network -----------------------------------------------------------------
// Keys and the ntfy topic stay out of anything printed or saved.
static String redact(String s) {
  if (strlen(BUSTIME_API_KEY)) s.replace(BUSTIME_API_KEY, "BUSTIME_API_KEY");
  if (strlen(NTFY_TOPIC)) s.replace(NTFY_TOPIC, "NTFY_TOPIC");
  return s;
}

// Runs curl, without a shell in between: some of these URLs come out of other
// people's feeds.
static int runCurl(const std::vector<String> &args, std::string &out) {
  int fds[2];
  if (pipe(fds)) return 0;
  fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) {
    std::vector<char *> argv;
    for (const String &a : args) argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    dup2(fds[1], 1);
    close(fds[0]);
    close(fds[1]);
    execvp("curl", argv.data());
    _exit(127);
  }
  close(fds[1]);
  char buf[65536];
  for (ssize_t n; (n = read(fds[0], buf, sizeof(buf))) > 0;) out.append(buf, n);
  close(fds[0]);
  waitpid(pid, nullptr, 0);

  // -w put the status code after the body, on its own line
  size_t nl = out.rfind('\n');
  int code = nl == out.npos ? 0 : atoi(out.c_str() + nl + 1);
  out.resize(nl == out.npos ? 0 : nl);
  return code;
}

// Saved replies are one file each, easy to write by hand: the request on the
// first line, the status code on the second, then the body. The names don't
// matter, except that a request made more than once gets its replies in name
// order, then the last of them again.
static String savedReply(const std::string &request) {
  static std::map<std::string, std::vector<String>> files;
  static std::map<std::string, size_t> asked;
  if (files.empty()) {
    struct dirent **names = nullptr;
    int n = scandir(g_hostNetDir.c_str(), &names, nullptr, alphasort);
    for (int i = 0; i < n; i++) {
      String path = g_hostNetDir + "/" + names[i]->d_name;
      free(names[i]);
      if (!path.endsWith(".reply")) continue;
      std::string line;
      std::ifstream f(path.c_str());
      if (std::getline(f, line)) files[line].push_back(path);
    }
    free(names);
  }
  const std::vector<String> &replies = files[request];
  if (replies.empty()) return "";
  return replies[min(asked[request]++, replies.size() - 1)];
}

static void saveReply(const std::string &request, int code, const std::string &body) {
  static std::map<std::string, int> count;
  std::string feed = g_hostFeed.c_str();
  std::replace(feed.begin(), feed.end(), ' ', '_');
  char name[80];
  snprintf(name, sizeof(name), "/%s-%02d.reply", feed.c_str(), ++count[feed]);
  std::ofstream f((g_hostNetDir + name).c_str(), std::ios::binary);
  f << request << "\n" << code << "\n" << redact(body).c_str();
}

int HTTPClient::send(const char *method, const String &body) {
  String range;
  for (const String &h : headers) if (h.startsWith("Range: ")) range = h;
  String asking = String(method) + " " + url;
  if (range.length()) asking += " " + range;
  if (body.length()) asking += " " + body;
  asking = redact(asking);
  asking.replace("\r", " ");
  asking.replace("\n", " ");
  std::string request = asking.c_str();
  reply = WiFiClient();
  int code = 0;

  if (g_hostNet == NET_REPLAY) {
    std::ifstream f(savedReply(request).c_str(), std::ios::binary);
    std::string asked, status;
    if (f && std::getline(f, asked) && std::getline(f, status)) {
      code = atoi(status.c_str());
      std::stringstream rest;
      rest << f.rdbuf();
      reply.body = rest.str();
    } else {
      printf("  ! no saved reply for %s\n", request.c_str());
    }
    return code;
  }

  // delay() is only pretend here, so anything the firmware does to stay under a
  // rate limit has to be done again for real.
  static std::map<String, time_t> lastAsked;
  int slashes = url.indexOf("//");
  String server = url.substring(0, url.indexOf('/', slashes + 2));
  struct timespec real;
  clock_gettime(CLOCK_REALTIME, &real);
  if (lastAsked.count(server) && real.tv_sec - lastAsked[server] < 2) {
    fflush(stdout);
    usleep(1100 * 1000);
  }

  // PREVIEW_UA replaces the firmware's User-Agent, which names its author.
  const char *ua = getenv("PREVIEW_UA");
  std::vector<String> args = {"curl", "-sg", "--http1.1", "--proto", "=http,https", "--max-time", "30",
                              "-A", ua ? String(ua) : userAgent, "-w", "\n%{http_code}"};
  for (const String &h : headers) { args.push_back("-H"); args.push_back(h); }
  if (!strcmp(method, "POST")) { args.push_back("--data-raw"); args.push_back(body); }
  args.push_back("--");
  args.push_back(url);
  code = runCurl(args, reply.body);
  clock_gettime(CLOCK_REALTIME, &real);
  lastAsked[server] = real.tv_sec;

  if (code != HTTP_CODE_OK && code != HTTP_CODE_PARTIAL_CONTENT) {
    printf("  ! HTTP %d from %s\n", code, redact(url).c_str());
  }
  if (g_hostNet == NET_RECORD) saveReply(request, code, reply.body);
  return code;
}

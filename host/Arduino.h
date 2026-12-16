#pragma once
// Just enough Arduino to build the feeds on a PC. Same names, same behavior,
// but only the parts this project uses -- if your feed needs something that
// isn't here, add it. See preview.cpp for what it's all for.
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include <string>

using std::max;
using std::min;

#define DEG_TO_RAD 0.017453292519943295
#define RAD_TO_DEG 57.295779513082320
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

typedef bool boolean;
typedef uint8_t byte;

inline bool isDigit(int c) { return c >= '0' && c <= '9'; }
inline bool isAlpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
inline bool isSpace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

// Time here is made up: delay() moves the clock on without waiting (unless
// you asked to watch), so a feed that takes a minute on the display takes no
// time at all. time(nullptr) moves with it; see clock.c.
unsigned long millis();
void delay(unsigned long ms);

long random(long howBig);
long random(long from, long to);
void randomSeed(unsigned long seed);

class String {
 public:
  String(const char *c = "") : s(c ? c : "") {}
  String(const std::string &o) : s(o) {}
  explicit String(char c) : s(1, c) {}
  explicit String(int v) : s(std::to_string(v)) {}
  explicit String(unsigned v) : s(std::to_string(v)) {}
  explicit String(long v) : s(std::to_string(v)) {}
  explicit String(unsigned long v) : s(std::to_string(v)) {}
  explicit String(double v, unsigned places = 2) {
    char b[64];
    snprintf(b, sizeof(b), "%.*f", (int)places, v);
    s = b;
  }

  unsigned length() const { return s.size(); }
  bool isEmpty() const { return s.empty(); }
  const char *c_str() const { return s.c_str(); }
  void reserve(unsigned n) { s.reserve(n); }

  char charAt(unsigned i) const { return i < s.size() ? s[i] : 0; }
  char operator[](unsigned i) const { return charAt(i); }
  void setCharAt(unsigned i, char c) { if (i < s.size()) s[i] = c; }

  int indexOf(const String &x, unsigned from = 0) const { return found(s.find(x.s, from)); }
  int indexOf(char c, unsigned from = 0) const { return found(s.find(c, from)); }
  int lastIndexOf(const String &x) const { return found(s.rfind(x.s)); }
  int lastIndexOf(const String &x, unsigned from) const { return found(s.rfind(x.s, from)); }
  int lastIndexOf(char c) const { return found(s.rfind(c)); }
  String substring(unsigned from, unsigned to = ~0u) const {
    if (from > to) std::swap(from, to);
    return from >= s.size() ? String() : String(s.substr(from, to - from));
  }
  bool startsWith(const String &x, unsigned at = 0) const {
    return at <= s.size() && s.compare(at, x.s.size(), x.s) == 0;
  }
  bool endsWith(const String &x) const {
    return s.size() >= x.s.size() && s.compare(s.size() - x.s.size(), x.s.size(), x.s) == 0;
  }

  void replace(const String &a, const String &b) {
    if (a.s.empty()) return;
    for (size_t p = 0; (p = s.find(a.s, p)) != s.npos; p += b.s.size()) s.replace(p, a.s.size(), b.s);
  }
  void replace(char a, char b) { std::replace(s.begin(), s.end(), a, b); }
  void remove(unsigned from, unsigned n = ~0u) { if (from < s.size()) s.erase(from, n); }
  void trim() {
    while (s.size() && isSpace((unsigned char)s.back())) s.pop_back();
    size_t i = 0;
    while (i < s.size() && isSpace((unsigned char)s[i])) i++;
    s.erase(0, i);
  }
  void toLowerCase() { for (char &c : s) if (c >= 'A' && c <= 'Z') c += 32; }
  void toUpperCase() { for (char &c : s) if (c >= 'a' && c <= 'z') c -= 32; }
  long toInt() const { return atol(s.c_str()); }
  float toFloat() const { return atof(s.c_str()); }

  bool concat(const char *x) { s += x; return true; }
  bool concat(const char *x, unsigned n) { s.append(x, n); return true; }
  String &operator+=(const String &x) { s += x.s; return *this; }
  String &operator+=(const char *x) { s += x; return *this; }
  String &operator+=(char c) { s += c; return *this; }
  String &operator+=(int v) { s += std::to_string(v); return *this; }

  bool operator==(const String &x) const { return s == x.s; }
  bool operator==(const char *x) const { return s == x; }
  bool operator!=(const String &x) const { return s != x.s; }
  bool operator!=(const char *x) const { return s != x; }
  bool operator<(const String &x) const { return s < x.s; }

 private:
  static int found(size_t p) { return p == std::string::npos ? -1 : (int)p; }
  std::string s;
};

inline String operator+(String a, const String &b) { return a += b; }
inline String operator+(String a, const char *b) { return a += b; }
inline String operator+(String a, char b) { return a += b; }
inline String operator+(String a, int b) { return a += String(b); }
inline String operator+(String a, long b) { return a += String(b); }
inline String operator+(String a, unsigned b) { return a += String(b); }
inline String operator+(const char *a, const String &b) { return String(a) += b; }

// ArduinoJson wants these to exist.
class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) { return 0; }
  virtual size_t write(const uint8_t *, size_t) { return 0; }
};
class Printable {
 public:
  virtual ~Printable() {}
  virtual size_t printTo(Print &) const = 0;
};

// The log you can't read on the board. Shown with --log.
struct HostSerial {
  void printf(const char *fmt, ...) __attribute__((format(printf, 2, 3)));
  void print(const char *s) { printf("%s", s); }
  void print(const String &s) { printf("%s", s.c_str()); }
  void println(const char *s = "") { printf("%s\n", s); }
  void println(const String &s) { printf("%s\n", s.c_str()); }
};
extern HostSerial Serial;

struct HostEsp {
  void restart();
};
extern HostEsp ESP;

class IPAddress {
 public:
  IPAddress(const String &ip = "") : text(ip) {}
  IPAddress(int a, int b, int c, int d)
      : text(String(a) + "." + b + "." + c + "." + d) {}
  String toString() const { return text; }

 private:
  String text;
};

// A reply's body, already here in full.
class Stream {
 public:
  int available() const { return (int)min<size_t>(body.size() - pos, 1024); }
  int read() { return pos < body.size() ? (unsigned char)body[pos++] : -1; }
  size_t readBytes(char *out, size_t n) {
    n = min(n, body.size() - pos);
    memcpy(out, body.data() + pos, n);
    pos += n;
    return n;
  }
  bool find(const char *what) {
    size_t p = body.find(what, pos);
    pos = p == body.npos ? body.size() : p + strlen(what);
    return p != body.npos;
  }

  std::string body;
  size_t pos = 0;
};

#include "util/text_utils.h"

// Text up to and including the first ". ", "! " or "? " -- the whole thing if
// there's no sentence break. The API's prose runs 4-5 sentences, far too
// long to marquee across 8 columns.
String firstSentence(const String &text) {
  int end = -1;
  for (const char *brk : {". ", "! ", "? "}) {
    int i = text.indexOf(brk);
    if (i >= 0 && (end < 0 || i < end)) end = i;
  }
  return end < 0 ? text : text.substring(0, end + 1);
}

// Headline text -> what the 14-segment font can draw: HTML entities decoded,
// and the common non-ASCII UTF-8 (curly quotes, dashes, accented letters)
// folded to plain ASCII. Anything else non-ASCII is dropped.
String asciiFold(const String &in) {
  String s = in;
  while (s.indexOf("&amp;") >= 0) s.replace("&amp;", "&");  // NPR sometimes escapes twice
  s.replace("&#38;", "&");
  s.replace("&#038;", "&");
  s.replace("&quot;", "\"");
  s.replace("&#39;", "'");
  s.replace("&#x27;", "'");
  s.replace("&apos;", "'");
  s.replace("&lt;", "<");
  s.replace("&gt;", ">");
  s.replace("\xE2\x80\x98", "'");   // curly single quotes
  s.replace("\xE2\x80\x99", "'");
  s.replace("\xE2\x80\x9C", "\"");  // curly double quotes
  s.replace("\xE2\x80\x9D", "\"");
  s.replace("\xE2\x80\x93", "-");   // en dash
  s.replace("\xE2\x80\x94", "-");   // em dash
  s.replace("\xE2\x80\xA6", "...");
  s.replace("\xC2\xA0", " ");       // no-break space

  String out;
  for (unsigned int i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c < 0x80) { out += (char)c; continue; }
    if (c == 0xC3 && i + 1 < s.length()) {   // Latin-1 letters: U+00C0-U+00FF
      static const char latin[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
      uint8_t lo = s[i + 1];
      if (lo >= 0x80 && lo <= 0xBF) out += latin[lo - 0x80];
      i++;
      continue;
    }
    // other multi-byte sequence: skip its continuation bytes
    while (i + 1 < s.length() && ((uint8_t)s[i + 1] & 0xC0) == 0x80) i++;
  }
  out.trim();
  return out;
}

// Pulls the first <tag>...</tag> value out of a flat XML blob. Not a real XML
// parser (no nesting/attribute/entity handling) -- CAP's <info> fields are
// flat text leaves and RSS <item>/<link> are too, so this is enough and avoids
// pulling in an XML library this project doesn't otherwise need.
String xmlTag(const String &xml, const char *tag) {
  String open  = String("<") + tag + ">";
  String close = String("</") + tag + ">";
  int i = xml.indexOf(open);
  if (i < 0) return "";
  i += open.length();
  int j = xml.indexOf(close, i);
  if (j < 0) return "";
  return xml.substring(i, j);
}

// The value of `name="..."` in one XML tag, "" if it isn't there.
String xmlAttr(const String &tag, const char *name) {
  String key = String(" ") + name + "=\"";
  int at = tag.indexOf(key);
  if (at < 0) return "";
  at += key.length();
  return tag.substring(at, tag.indexOf('"', at));
}

// Sonos nests XML inside XML, escaped once per level.
String xmlUnescape(String s) {
  s.replace("&lt;", "<");
  s.replace("&gt;", ">");
  s.replace("&quot;", "\"");
  s.replace("&amp;", "&");  // last, so "&amp;apos;" comes out "&apos;" for asciiFold()
  return s;
}

// HTML fragment -> plain display text: tags dropped, entities and non-ASCII
// folded by asciiFold(), runs of whitespace collapsed.
String stripTags(const String &html) {
  String s;
  bool inTag = false;
  for (unsigned int i = 0; i < html.length(); i++) {
    char c = html[i];
    if (c == '<') inTag = true;
    else if (c == '>') inTag = false;
    else if (!inTag) s += (c == '\n' || c == '\t') ? ' ' : c;
  }
  s.replace("&nbsp;", " ");
  for (int i = s.indexOf("&#"); i >= 0; i = s.indexOf("&#", i)) {  // numeric entities
    int end = s.indexOf(';', i);
    if (end < 0 || end - i > 8) break;
    long n = s.substring(i + 2, end).toInt();
    String r = (n == 8216 || n == 8217) ? "'" : (n == 8220 || n == 8221) ? "\""
             : (n == 8211 || n == 8212) ? "-" : (n >= 32 && n < 127) ? String((char)n) : "";
    s = s.substring(0, i) + r + s.substring(end + 1);
  }
  s = asciiFold(s);
  while (s.indexOf("  ") >= 0) s.replace("  ", " ");
  s.trim();
  return s;
}

// Value of `key` in a URL's query string, or "".
String urlParam(const String &url, const char *key) {
  String k = String(key) + "=";
  int i = url.indexOf("?" + k);
  if (i < 0) i = url.indexOf("&" + k);
  if (i < 0) return "";
  i += k.length() + 1;
  int j = url.indexOf('&', i);
  return url.substring(i, j < 0 ? url.length() : j);
}

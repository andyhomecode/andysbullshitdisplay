#pragma once
#include <Arduino.h>

// Anything from the network goes through asciiFold() (or stripTags(), which
// calls it) before it reaches the display: the font is ASCII only.
String asciiFold(const String &in);
String stripTags(const String &html);      // HTML -> plain text
String firstSentence(const String &text);

// Not a real XML parser: flat text search, which is all these feeds need.
String xmlTag(const String &xml, const char *tag);   // text of the first <tag>
String xmlAttr(const String &tag, const char *name);  // name="..." inside one tag
String xmlUnescape(String s);
String urlParam(const String &url, const char *key);

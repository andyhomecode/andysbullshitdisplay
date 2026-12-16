#include "feeds/feed.h"
#include <WiFiUdp.h>    // SSDP, to find the speakers

//  ____
// / ___|  ___  _ __   ___  ___
// \___ \ / _ \| '_ \ / _ \/ __|
//  ___) | (_) | | | | (_) \__ \
// |____/ \___/|_| |_|\___/|___/
//
// What's playing in SONOS_ROOMS, asked of the speakers themselves over the LAN
// (UPnP SOAP on port 1400 -- no key, no cloud). However the rooms are grouped,
// only a group's lead speaker knows the track, and the lead is whichever one
// playback was started from. So each fetch asks any speaker for the group
// layout, then asks each room's lead in turn until one is playing: the first
// room in the list wins. That first speaker is found by SSDP and kept until it
// stops answering.
//
// Spotify and Sonos Radio send artist and title. NPR One sends only the audio
// URL: a newscast just says so, and a podcast episode is looked up in NPR's
// feed for the show (the URL's `p=`) by its episode ID (`awEpisodeId=`).
#define SONOS_REFETCH_MS   15000      // shorter than a cycle, so fresh every cycle
#define SONOS_FIND_MS      300000     // with no speaker known, search again this often
#define SONOS_SSDP_PORT    51900      // our end of the SSDP search
#define NPR_FEED_URL_BASE  "https://feeds.npr.org/"
#define NPR_FEED_MAX_BYTES 65536      // newest episodes come first; give up past this

struct NowPlaying {
  String who;   // "Bobbi Humphrey", "Up First", "NPR"
  String what;  // "The Sidewinder", the episode title, "Newscast"
  bool   valid = false;
};
static NowPlaying g_sonos;
static String     g_sonosIp;  // any speaker in the house; the group layout comes from it

// SSDP: multicast a search for Sonos players and take the first to answer.
static String sonosFind() {
  WiFiUDP udp;
  if (!udp.begin(SONOS_SSDP_PORT)) return "";
  udp.beginPacket(IPAddress(239, 255, 255, 250), 1900);
  udp.print("M-SEARCH * HTTP/1.1\r\n"
            "HOST: 239.255.255.250:1900\r\n"
            "MAN: \"ssdp:discover\"\r\n"
            "MX: 1\r\n"
            "ST: urn:schemas-upnp-org:device:ZonePlayer:1\r\n\r\n");
  udp.endPacket();

  String ip;
  char buf[512];
  unsigned long start = millis();
  while (!ip.length() && millis() - start < 2000) {
    if (udp.parsePacket() <= 0) { delay(10); continue; }
    int n = udp.read(buf, sizeof(buf) - 1);
    buf[n > 0 ? n : 0] = '\0';
    if (strstr(buf, "Sonos")) ip = udp.remoteIP().toString();  // a Hue bridge answers every search
  }
  udp.stop();
  return ip;
}

// One SOAP call to a speaker: `service` is the UPnP service ("AVTransport"),
// `path` its control URL, `args` the action's arguments as XML.
static bool sonosSoap(const String &ip, const char *path, const char *service,
               const char *action, const char *args, String &out) {
  String urn = String("urn:schemas-upnp-org:service:") + service + ":1";
  HttpRequest req(action, "http://" + ip + ":1400" + path, 2000);
  req.connectMs   = 1500;
  req.contentType = "text/xml; charset=\"utf-8\"";
  req.header      = "SOAPACTION";
  req.headerValue = "\"" + urn + "#" + action + "\"";
  req.body = String("<?xml version=\"1.0\"?>"
      "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
      "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:") +
      action + " xmlns:u=\"" + urn + "\">" + args + "</u:" + action + "></s:Body></s:Envelope>";
  return fetchText(req, out);
}

// The IP of the lead speaker of the group that `room` is in, from the group
// layout: <ZoneGroup Coordinator="RINCON_..."> around members like
// <ZoneGroupMember UUID="RINCON_..." Location="http://192.168.1.20:1400/..." ZoneName="Desk">.
static String sonosLeadIp(const String &layout, const char *room) {
  int m = layout.indexOf(String("ZoneName=\"") + room + "\"");
  int g = m < 0 ? -1 : layout.lastIndexOf("<ZoneGroup ", m);
  int c = g < 0 ? -1 : layout.indexOf("Coordinator=\"", g);
  if (c < 0) return "";
  c += 13;
  String uuid = layout.substring(c, layout.indexOf('"', c));
  int u = layout.indexOf("UUID=\"" + uuid + "\"", g);
  int l = u < 0 ? -1 : layout.indexOf("Location=\"http://", u);
  if (l < 0) return "";
  l += 17;
  return layout.substring(l, layout.indexOf(':', l));
}

// Drops the reissue tags streaming services tack on: "So Danco Samba -
// 1996 Remastered", "Help! (Remastered 2009)", "Song - Mono Version".
static String sonosCleanTitle(String t) {
  for (;;) {
    int cut = (t.endsWith(")") || t.endsWith("]"))
                ? max(t.lastIndexOf(" ("), t.lastIndexOf(" ["))
                : t.lastIndexOf(" - ");
    if (cut <= 0) return t;
    String tail = t.substring(cut);
    tail.toLowerCase();
    if (tail.indexOf("remaster") < 0 && tail.indexOf("version") < 0 &&
        tail.indexOf("mono") < 0 && tail.indexOf("stereo") < 0) return t;
    t = t.substring(0, cut);
  }
}

// NPR One podcast episode -> show name and episode title, from NPR's feed for
// the show. The feed runs to megabytes but is newest-first, so stream it and
// stop at the episode. Each <item>'s <title> comes before its audio URL (which
// carries the episode ID), so the last title seen when the ID turns up is the
// episode's; the feed's first title is the show's. False if the feed didn't
// load; `episode` stays empty if it loaded but the episode wasn't near the top.
static bool nprEpisode(const String &showId, const String &episodeId, String &show, String &episode) {
  String buf, title;
  show = "";
  episode = "";
  HttpRequest req("NPR FEED", NPR_FEED_URL_BASE + showId + "/podcast.xml");
  bool loaded = fetchChunks(req, NPR_FEED_MAX_BYTES, [&](const char *chunk) {
    buf += chunk;
    for (;;) {
      int t0 = buf.indexOf("<title>");
      int id = buf.indexOf(episodeId);
      if (id >= 0 && (t0 < 0 || id < t0)) { episode = title; return episode.isEmpty(); }
      int t1 = t0 < 0 ? -1 : buf.indexOf("</title>", t0);
      if (t1 < 0) {  // no whole title buffered yet: keep enough to finish a split match
        buf.remove(0, t0 >= 0 ? t0 : max(0, (int)buf.length() - 64));
        return true;
      }
      title = buf.substring(t0 + 7, t1);
      title.replace("<![CDATA[", "");
      title.replace("]]>", "");
      title = asciiFold(title);
      if (!show.length()) show = title;
      buf.remove(0, t1 + 8);
    }
  });
  if (!loaded) return false;

  show.replace(" from NPR", "");  // "Up First from NPR"
  Serial.printf("NPR FEED %s: %s / %s\n", showId.c_str(), show.c_str(),
                episode.length() ? episode.c_str() : "(episode not found)");
  return true;
}

// NPR One track URL -> who/what. The feed lookup is cached per episode.
static void sonosNpr(const String &uri, NowPlaying &np) {
  np.who = "NPR";
  if (uri.indexOf("isNewscast=true") >= 0 || uri.indexOf("/newscasts/") >= 0) {
    np.what = "Newscast";
    return;
  }
  static String cachedEp, cachedShow, cachedTitle;
  String ep = urlParam(uri, "awEpisodeId"), showId = urlParam(uri, "p");
  if (ep.length() && showId.length() && ep != cachedEp) {
    String show, title;
    if (nprEpisode(showId, ep, show, title)) {  // a failed load retries next fetch
      cachedEp    = ep;
      cachedShow  = show;
      cachedTitle = title;
    }
  }
  if (ep.length() && ep == cachedEp) {
    if (cachedShow.length()) np.who = cachedShow;
    np.what = cachedTitle;
  }
}

// What the group led by the speaker at `lead` is playing. Not valid if it isn't.
static NowPlaying sonosPlaying(const String &lead) {
  const char *AVT = "/MediaRenderer/AVTransport/Control";
  const char *ID0 = "<InstanceID>0</InstanceID>";
  NowPlaying np;
  String resp;
  if (!sonosSoap(lead, AVT, "AVTransport", "GetTransportInfo", ID0, resp)) return np;
  String state = xmlTag(resp, "CurrentTransportState");
  if (state != "PLAYING") {
    Serial.printf("SONOS: %s %s\n", lead.c_str(), state.c_str());
    return np;
  }
  if (!sonosSoap(lead, AVT, "AVTransport", "GetPositionInfo", ID0, resp)) return np;

  String uri    = xmlUnescape(xmlTag(resp, "TrackURI"));
  String meta   = xmlUnescape(xmlTag(resp, "TrackMetaData"));
  String title  = asciiFold(xmlTag(meta, "dc:title"));
  String artist = asciiFold(xmlTag(meta, "dc:creator"));
  String radio  = asciiFold(xmlTag(meta, "r:streamContent"));  // "ARTIST - TITLE" on some stations
  if (title.startsWith("x-")) title = "";                       // some stations put the stream URL here
  if (radio.startsWith("ZPSTR_")) radio = "";                   // "ZPSTR_BUFFERING" and the like

  if (title.length() && artist.length()) {
    np.who  = artist;
    np.what = sonosCleanTitle(title);
  } else if (radio.length()) {
    int dash = radio.indexOf(" - ");
    np.who  = dash < 0 ? "" : radio.substring(0, dash);
    np.what = dash < 0 ? radio : radio.substring(dash + 3);
  } else if (uri.indexOf("NPROne=true") >= 0) {
    sonosNpr(uri, np);
  } else {
    np.what = sonosCleanTitle(title);
  }
  np.valid = np.who.length() || np.what.length();
  return np;
}

static void fetchSonos() {
  static RefetchTimer findTimer;
  g_sonos.valid = false;
  if (!g_sonosIp.length() && !findTimer.due(SONOS_FIND_MS)) return;

  if (!g_sonosIp.length()) {
    progBegin();
    g_sonosIp = sonosFind();
    progEnd();
    Serial.printf("SONOS: found %s\n", g_sonosIp.length() ? g_sonosIp.c_str() : "nothing");
    if (!g_sonosIp.length()) return;
  }

  String resp;
  if (!sonosSoap(g_sonosIp, "/ZoneGroupTopology/Control", "ZoneGroupTopology",
                 "GetZoneGroupState", "", resp)) {
    g_sonosIp = "";  // gone or moved -- search again
    return;
  }
  String layout = xmlUnescape(xmlTag(resp, "ZoneGroupState"));

  String asked;  // leads already tried: rooms in one group share theirs
  for (const char *room : SONOS_ROOMS) {
    String lead = sonosLeadIp(layout, room);
    if (!lead.length() || asked.indexOf(lead + " ") >= 0) continue;
    asked += lead + " ";
    g_sonos = sonosPlaying(lead);
    if (!g_sonos.valid) continue;
    Serial.printf("SONOS: %s: %s / %s\n", room, g_sonos.who.c_str(), g_sonos.what.c_str());
    return;
  }
  if (!asked.length()) Serial.println("SONOS: rooms not found");
}

// PLAYING, then who (artist / show) and what (song / episode).
static bool showSonos(long) {
  if (!g_sonos.valid) return false;
  showHeader(center8("PLAYING"));
  if (g_sonos.who.length())  showFadeFrame(g_sonos.who, 1500);
  if (g_sonos.what.length()) showFadeFrame(g_sonos.what, 2000);
  return true;
}

const Feed sonosFeed = {"sonos", showSonos, [] { return g_sonos.valid; }, fetchSonos, SONOS_REFETCH_MS};

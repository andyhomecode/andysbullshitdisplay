// The helpers everything else leans on. Run with: pio test -e preview
#include <unity.h>
#include "countdowns/countdowns.h"
#include "display/display.h"
#include "util/geo.h"
#include "util/text_utils.h"
#include "util/time_utils.h"

#define SAME(want, got) TEST_ASSERT_EQUAL_STRING(want, String(got).c_str())

void setUp() {}
void tearDown() {}

static void test_days_from_civil() {
  TEST_ASSERT_EQUAL(0, daysFromCivil(1970, 1, 1));
  TEST_ASSERT_EQUAL(-1, daysFromCivil(1969, 12, 31));
  TEST_ASSERT_EQUAL(11016, daysFromCivil(2000, 2, 29));
  TEST_ASSERT_EQUAL(1, daysFromCivil(2100, 3, 1) - daysFromCivil(2100, 2, 28));  // not a leap year
}

static void test_iso_to_epoch() {
  TEST_ASSERT_EQUAL(1788805847, isoToEpoch("2026-09-07T18:30:47Z"));
  TEST_ASSERT_EQUAL(1788805847, isoToEpoch("2026-09-07T14:30:47-04:00"));
  TEST_ASSERT_EQUAL(1788805847, isoToEpoch("2026-09-07T14:30:47.967-04:00"));  // BusTime
  TEST_ASSERT_EQUAL(1788805847, isoToEpoch("2026-09-08T03:30:47+09:00"));
  TEST_ASSERT_EQUAL(0, isoToEpoch(""));
  TEST_ASSERT_EQUAL(0, isoToEpoch(nullptr));
  TEST_ASSERT_EQUAL(0, isoToEpoch("soon"));
}

static void test_local_times() {
  setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
  tzset();
  SAME("2-30pm", hhmmAmPm(isoToEpoch("2026-09-07T18:30:00Z")));
  SAME("12-05am", hhmmAmPm(isoToEpoch("2026-01-07T05:05:00Z")));
  SAME("12-05pm", hhmmAmPm(isoToEpoch("2026-01-07T17:05:00Z")));

  long now = isoToEpoch("2026-09-07T23:50:00-04:00");
  SAME("Today", daysAwayText(now + 5 * 60, now));
  SAME("Tomorrow", daysAwayText(now + 15 * 60, now));  // by the calendar, not 24 hours
  SAME("in 3d", daysAwayText(now + 3 * 86400, now));

  TEST_ASSERT_EQUAL(daysFromCivil(2026, 9, 7) * 86400L + 23 * 3600 + 50 * 60, nowNyWallSec(now));
}

static void test_ascii_fold() {
  SAME("\"It's\" - cafe & co", asciiFold("“It’s” — café &amp; co"));
  SAME("plain", asciiFold("plain"));
  SAME("", asciiFold("日本"));
}

static void test_first_sentence() {
  SAME("One.", firstSentence("One. Two."));
  SAME("Really?", firstSentence("Really? Yes."));
  SAME("It's 3.5 ft", firstSentence("It's 3.5 ft"));
}

static void test_xml() {
  SAME("Flood", xmlTag("<a><event>Flood</event><event>Two</event></a>", "event"));
  SAME("", xmlTag("<a></a>", "event"));
  SAME("DSS 14", xmlAttr("<dish name=\"DSS 14\" az=\"1\">", "name"));
  SAME("", xmlAttr("<dish>", "name"));
  SAME("<a href=\"x\">&</a>", xmlUnescape("&lt;a href=&quot;x&quot;&gt;&amp;&lt;/a&gt;"));
  SAME("a b", stripTags("<p>a\n  <em>b</em></p>"));
}

static void test_url_param() {
  SAME("500", urlParam("http://x/a.mp3?p=500&awEpisodeId=ep-2", "p"));
  SAME("ep-2", urlParam("http://x/a.mp3?p=500&awEpisodeId=ep-2", "awEpisodeId"));
  SAME("", urlParam("http://x/a.mp3?p=500", "q"));
}

static void test_geo() {
  // New York to London, near enough
  TEST_ASSERT_FLOAT_WITHIN(20, 5570, haversineKm(40.71, -74.01, 51.51, -0.13));
  TEST_ASSERT_FLOAT_WITHIN(2, 51, bearingDeg(40.71, -74.01, 51.51, -0.13));
  SAME("N", compass8(0));
  SAME("N", compass8(350));
  SAME("NE", compass8(45));
  SAME("W", compass8(270));
}

static void test_frames() {
  SAME("   HI   ", center8("HI"));
  SAME("TOO LONG", center8("TOO LONG TO FIT"));
  // Each dot rides on the character before it.
  TEST_ASSERT_EQUAL(7, foldDots("N.P. WELL").length());
  TEST_ASSERT_EQUAL(glyphFor('P') | ALPHANUM_SEG_DP, glyphFor(foldDots("N.P.")[1]));
}

static void showNothing(long) {}

static void test_countdown_phases() {
  setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
  tzset();
  static bool on = true;
  static const Phase PHASES[] = {
    {{2026, 11, 18, 15, 0}, 10, false, showNothing},
    {{2026, 11, 19,  0, 1},  1, true,  showNothing},
  };
  const Countdown c = {"test", &on, PHASES, 2};
  TEST_ASSERT_TRUE(currentPhase(c, isoToEpoch("2026-11-18T14:59:59-05:00")) == &PHASES[0]);
  TEST_ASSERT_TRUE(currentPhase(c, isoToEpoch("2026-11-18T15:00:00-05:00")) == &PHASES[1]);
  TEST_ASSERT_TRUE(currentPhase(c, isoToEpoch("2026-11-19T00:00:59-05:00")) == &PHASES[1]);
  TEST_ASSERT_TRUE(currentPhase(c, isoToEpoch("2026-11-19T00:01:00-05:00")) == nullptr);
  TEST_ASSERT_TRUE(currentPhase(c, 1000) == nullptr);  // no NTP yet
  on = false;
  TEST_ASSERT_TRUE(currentPhase(c, isoToEpoch("2026-11-18T12:00:00-05:00")) == nullptr);
}

// Which of its phases a countdown is in; -1 for none.
static int phaseOf(const Countdown &c, const char *iso) {
  const Phase *p = currentPhase(c, isoToEpoch(iso));
  return p ? p - c.phases : -1;
}
static int newYearPhase(const char *iso)   { return phaseOf(newYearCountdown, iso); }
static int christmasPhase(const char *iso) { return phaseOf(christmasCountdown, iso); }

static void test_christmas() {
  setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
  tzset();
  TEST_ASSERT_EQUAL(-1, christmasPhase("2026-11-30T23:59:59-05:00"));
  TEST_ASSERT_EQUAL(1, christmasPhase("2026-12-01T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(2, christmasPhase("2026-12-24T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(3, christmasPhase("2026-12-24T20:00:00-05:00"));
  TEST_ASSERT_EQUAL(4, christmasPhase("2026-12-24T23:57:00-05:00"));
  TEST_ASSERT_EQUAL(5, christmasPhase("2026-12-25T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(6, christmasPhase("2026-12-25T01:00:00-05:00"));
  TEST_ASSERT_EQUAL(6, christmasPhase("2026-12-25T23:59:59-05:00"));
  TEST_ASSERT_EQUAL(-1, christmasPhase("2026-12-26T00:00:00-05:00"));  // over to New Year
  TEST_ASSERT_EQUAL(1, christmasPhase("2027-12-01T00:00:00-05:00"));
}

static void test_new_year() {
  setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1);
  tzset();
  TEST_ASSERT_EQUAL(-1, newYearPhase("2026-12-25T23:59:59-05:00"));
  TEST_ASSERT_EQUAL(3, newYearPhase("2026-12-26T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(4, newYearPhase("2026-12-31T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(5, newYearPhase("2026-12-31T20:00:00-05:00"));
  TEST_ASSERT_EQUAL(6, newYearPhase("2026-12-31T23:57:00-05:00"));
  TEST_ASSERT_EQUAL(6, newYearPhase("2026-12-31T23:59:59-05:00"));
  TEST_ASSERT_EQUAL(0, newYearPhase("2027-01-01T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(1, newYearPhase("2027-01-01T01:00:00-05:00"));
  TEST_ASSERT_EQUAL(-1, newYearPhase("2027-01-02T00:00:00-05:00"));
  TEST_ASSERT_EQUAL(6, newYearPhase("2028-12-31T23:58:00-05:00"));  // leap year, and still going
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_days_from_civil);
  RUN_TEST(test_iso_to_epoch);
  RUN_TEST(test_local_times);
  RUN_TEST(test_ascii_fold);
  RUN_TEST(test_first_sentence);
  RUN_TEST(test_xml);
  RUN_TEST(test_url_param);
  RUN_TEST(test_geo);
  RUN_TEST(test_frames);
  RUN_TEST(test_countdown_phases);
  RUN_TEST(test_new_year);
  RUN_TEST(test_christmas);
  return UNITY_END();
}

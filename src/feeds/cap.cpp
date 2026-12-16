#include "feeds/cap.h"
#include "display/display.h"

// Fails OPEN: excludes only known-low values, rather than requiring known-high
// ones. A real active alert with blank/"Unknown" severity or urgency (a CAP
// producer under time pressure not filling every field -- seen for real in
// NWS's own active-alerts list, which currently has a "Test Message" entry
// with severity=Unknown, urgency=Unknown right alongside genuine warnings)
// must still get through; silently dropping a real emergency because a field
// was left blank is worse than showing one that turns out to be routine.
//
// category=="Health" is excluded the same way. Caught live on 2026-09-12: a
// "Public Pool Closure" notice and a real "Basement Preparedness" flood-prep
// advisory both carried identical severity=Severe/urgency=Immediate (NYC's
// Everbridge setup tags nearly everything that way), so severity/urgency
// alone couldn't tell them apart -- but their CAP <category> did: Health vs.
// Geo. See "NYC OEM alert categories" in docs/data-sources.md for the full CAP
// category table and why this is a denylist (Health only) rather than an
// allowlist of "emergency" categories -- the same fails-open reasoning as
// above applies: NYC's own category tagging doesn't reliably match the CAP
// spec's semantics (that flood-prep alert was Geo, not Met, despite the spec
// listing flood as the example under Met), so guessing every category a real
// emergency might land in is riskier than excluding the one confirmed-noisy
// category.
// Tunable exception: a Moderate-severity alert with urgency=Immediate still
// gets through even though Moderate is normally treated as low. Reasoning:
// NWS/NYC OEM tag Advisory-level products (e.g. Flood *Advisory*, as opposed
// to a Severe-severity Flood *Warning*) as severity=Moderate -- an Advisory
// that's already Immediate is worth showing, while non-Immediate
// Minor/Moderate noise should stay filtered. Set to false to go back to
// filtering out all Minor/Moderate severity regardless of urgency.
#define OEM_MODERATE_IMMEDIATE_PASSES true

// Missing/endangered "Vulnerable Adult" alerts (headline
// "Notify NYC - Missing Vulnerable Adult Alert - <name> (NYC)", confirmed
// live 2026-09-13) carry category=Rescue, severity=Extreme,
// urgency=Immediate -- the same fields a genuine rescue-in-progress would
// carry, so unlike the Health/category split above, severity/urgency/category
// alone can't tell them apart. Blanket-excluding category=="Rescue" would
// risk hiding a real rescue emergency, so this matches on the headline text
// instead, same as the English/ASCII title checks (oemTitleLooksEnglish).
static bool oemIsVulnerablePersonAlert(const String &headline) {
  String h = headline;
  h.toLowerCase();
  return h.indexOf("vulnerable") >= 0;
}

bool capIsHighUrgency(const CapAlert &a) {
  bool severityLow = (a.severity == "Minor" || a.severity == "Moderate");
  if (OEM_MODERATE_IMMEDIATE_PASSES && a.severity == "Moderate" && a.urgency == "Immediate") {
    severityLow = false;
  }
  bool urgencyLow  = (a.urgency  == "Future" || a.urgency  == "Past");
  bool categoryLow = (a.category == "Health");
  bool vulnerable  = oemIsVulnerablePersonAlert(a.headline);
  return !severityLow && !urgencyLow && !categoryLow && !vulnerable;
}

// Shows a CAP alert as a blinking source tag ("NWS", "OEM GEO") followed by
// the event name -- only the source tag blinks, to catch the eye; the event
// text stays steady since blinking while it scrolls makes it hard to read.
// The tag is a fixed short label so it just snaps in (showText); the event
// is content, so it gets the fade/slide/marquee treatment (showFadeFrame).
void showAlert(const char *source, const String &event) {
  if (!event.length()) return;
  setBrightnessBoth(BRIGHT_FULL);
  blink(true);
  showText(source, -1, 1200);
  blink(false);
  showFadeFrame(event, 2500);
}

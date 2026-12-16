#!/bin/sh
# Plays the feeds from the replies in test/replies/ and compares what the
# display would show with test/replies/expected.txt.
#
#   test/replay.sh            check
#   test/replay.sh --update   the new frames are right; keep them
cd "$(dirname "$0")/.." || exit 1
PREVIEW=.pio/build/preview/program
EXPECTED=test/replies/expected.txt
tools/preview --list > /dev/null || exit 1

# Without keys these two have nothing to ask for.
if ! [ -f include/secrets.h ]; then
  echo "Needs include/secrets.h; a plain copy of secrets.h.example will do."
  exit 1
fi

frames() {
  "$PREVIEW" --replay test/replies --sonos 192.0.2.10 \
    "ntfy urgent" "nws alert" "oem alert" quake squawk aurora ntfy plane sonos \
    trains buses air uv well iss hurricane launch sports news tide
  echo "--- planes: to LGA, on a nonsense route (no origin), to JFK (hidden)"
  "$PREVIEW" --replay test/replies plane plane plane
  echo "--- sonos: only the dining room playing, then both"
  "$PREVIEW" --replay test/replies --sonos 192.0.2.20 sonos
  "$PREVIEW" --replay test/replies --sonos 192.0.2.30 sonos
  # No network, but they turn over at odd moments
  for at in 2026-12-31T23:59 2027-01-01T00:00 2028-02-29T12:00 2026-06-20T12:00; do
    echo "--- $at"
    "$PREVIEW" --seed 7 --at $at season seasons moon
  done
  echo "--- the countdowns"
  "$PREVIEW" --seed 7 --at 2026-11-19T12:00 retirement gta
  for at in 2026-12-27T12:00 2026-12-31T10:30 2027-01-01T09:00 2027-01-02T09:00; do
    "$PREVIEW" --seed 7 --at $at "new year"
  done
  # Santa's route: not yet, just off, over Japan, over London
  for at in 2026-12-16T13:00 2026-12-24T04:59 2026-12-24T05:00 2026-12-24T10:30 2026-12-24T19:59; do
    "$PREVIEW" --seed 7 --at $at christmas
  done
  echo "--- takeovers, with every alert there is in between"
  for at in 2026-12-24T22:48 2026-12-24T23:59 2026-12-31T21:00 2026-12-31T23:59; do
    "$PREVIEW" --replay test/replies --at $at cycle
  done
}

if [ "$1" = --update ]; then
  frames > $EXPECTED && echo "Updated $EXPECTED"
else
  frames | diff -u $EXPECTED - && echo "All frames as expected"
fi

#pragma once
// Countdowns to one particular day, with as much fuss as the display can make.
// Both are examples to copy: each is a Feed in the ALWAYS table in
// feeds/schedule.cpp, with an on/off switch in config.h.
#include "feeds/feed.h"
#include "display/transitions.h"

extern const Feed retirementFeed;
extern const Feed gtaFeed;

// Retirement's two party modes take over the whole display. True if one is on
// (and it just played a round): skip the rest of the cycle.
bool showRetirementTakeover();

void demoRetirement();  // both parties, once each
void demoGta();         // all three countdowns, once each

// --- Shared by both -------------------------------------------------------------

void showParty(const char *const frames[], int n, const char *banner);
// Lands `to` over whatever's showing through a random transition.
void landRandomly(const String &to);

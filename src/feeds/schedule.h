#pragma once
#include "feeds/feed.h"

// One pass of the display: fetch what's due, then show it all.
void runCycle();

// The name of every countdown and feed, in the order of the tables in
// schedule.cpp. nullptr past the end.
const char *nameAt(size_t i);

// Shows one of them now, due or not. "NO <name>" means it had nothing.
void playAt(size_t i);

void demoFeeds();       // the ones named in DEMO_FEEDS
void demoCountdowns();  // every phase of every countdown that's on, as of its last minute

#pragma once
#include "feeds/feed.h"

// One pass of the display: fetch what's due, then show it all.
void runCycle();

// Every feed, in the order of the tables in schedule.cpp. nullptr past the end.
const Feed *feedAt(size_t i);

// Fetches and shows one feed, due or not. "NO <name>" means it had nothing.
void playFeed(const Feed &f);

// Plays the feeds named in DEMO_FEEDS.
void demoFeeds();

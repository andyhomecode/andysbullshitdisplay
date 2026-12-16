#pragma once

// Joins the saved network. If there isn't one, or it won't have us, opens the
// setup network and its page instead, and restarts when that's done. So it
// only returns once we're online.
void connectWiFi();

// Returns right away if we're still online. If not, says NO WI-FI while it
// gives the connection a minute to come back, then restarts.
void waitForWiFi();

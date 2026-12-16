#pragma once
//  _                 _ _                    _            _
// | | ___   __ _  __| (_)_ __   __ _    ___| | ___   ___| | __
// | |/ _ \ / _` |/ _` | | '_ \ / _` |  / __| |/ _ \ / __| |/ /
// | | (_) | (_| | (_| | | | | | (_| | | (__| | (_) | (__|   <
// |_|\___/ \__,_|\__,_|_|_| |_|\__, |  \___|_|\___/ \___|_|\_\ .
//                              |___/
//
// Fetches block loop(), so while a fetch cycle runs the display shows the
// 24h time ("14-05"), dim, with one decimal point stepping along the bottom
// -- one column per finished HTTP call, bouncing back off either end. The
// clock digits scramble in through random segment noise, scramble again
// when the minute ticks over mid-fetch, and scramble out when the pass is
// done. progReset() at the top of the fetch section each pass,
// progBegin()/progEnd() around each call, progFinish() after the last one.
// No NTP clock yet -> just the dot.

void progReset();
void progBegin();
void progEnd(char result);
void progFinish();

#include "feeds/feed.h"

//  _____ ____    _
// |___  |___ \  | | _____
//    / /  __) | | |/ / _ \ .
//   / /  / __/  |   < (_) |
//  /_/  |_____| |_|\_\___/
//
// Japan's traditional calendar splits the year into 72 seasons of about five
// days, each named for what nature's up to. Dates are the modern ones (they
// can drift a day by year), via nippon.com. No fetch.
struct Ko {
  uint8_t month, day;  // first day
  const char *what;
};
const Ko KO[] = {  // from Jan 1; the traditional year starts at Feb 4
  { 1,  1, "Wheat sprouts under the snow"},
  { 1,  5, "Parsley thrives"},
  { 1, 10, "Springs begin to thaw"},
  { 1, 15, "Pheasants start to call"},
  { 1, 20, "Butterburs bud"},
  { 1, 25, "Ice thickens on the streams"},
  { 1, 30, "Hens start laying eggs"},
  { 2,  4, "East wind melts the ice"},
  { 2,  9, "Bush warblers sing in the mountains"},
  { 2, 14, "Fish come up through the ice"},
  { 2, 19, "Rain wets the soil"},
  { 2, 24, "Mist starts to linger"},
  { 3,  1, "Grass sprouts, trees bud"},
  { 3,  6, "Hibernating insects come out"},
  { 3, 11, "First peach blossoms"},
  { 3, 16, "Caterpillars become butterflies"},
  { 3, 21, "Sparrows start to nest"},
  { 3, 26, "First cherry blossoms"},
  { 3, 31, "Distant thunder"},
  { 4,  5, "Swallows return"},
  { 4, 10, "Wild geese fly north"},
  { 4, 15, "First rainbows"},
  { 4, 20, "First reeds sprout"},
  { 4, 25, "Last frost, rice seedlings grow"},
  { 4, 30, "Peonies bloom"},
  { 5,  5, "Frogs start singing"},
  { 5, 10, "Worms surface"},
  { 5, 15, "Bamboo shoots sprout"},
  { 5, 21, "Silkworms feast on mulberry leaves"},
  { 5, 26, "Safflowers bloom"},
  { 5, 31, "Wheat ripens for harvest"},
  { 6,  6, "Praying mantises hatch"},
  { 6, 11, "Rotten grass becomes fireflies"},
  { 6, 16, "Plums turn yellow"},
  { 6, 21, "Self-heal withers"},
  { 6, 27, "Irises bloom"},
  { 7,  2, "Crow-dipper sprouts"},
  { 7,  7, "Warm winds blow"},
  { 7, 12, "First lotus blossoms"},
  { 7, 17, "Hawks learn to fly"},
  { 7, 23, "Paulownia trees go to seed"},
  { 7, 29, "Earth is damp, air is humid"},
  { 8,  3, "Great rains sometimes fall"},
  { 8,  8, "Cool winds blow"},
  { 8, 13, "Evening cicadas sing"},
  { 8, 18, "Thick fog descends"},
  { 8, 23, "Cotton flowers open"},
  { 8, 28, "The heat starts to fade"},
  { 9,  2, "Rice ripens"},
  { 9,  8, "Dew glistens white on the grass"},
  { 9, 13, "Wagtails sing"},
  { 9, 18, "Swallows leave"},
  { 9, 23, "Thunder goes quiet"},
  { 9, 28, "Insects hole up underground"},
  {10,  3, "Farmers drain the fields"},
  {10,  8, "Wild geese return"},
  {10, 13, "Chrysanthemums bloom"},
  {10, 18, "Crickets chirp by the door"},
  {10, 23, "First frost"},
  {10, 28, "Light rains sometimes fall"},
  {11,  2, "Maples and ivy turn yellow"},
  {11,  7, "Camellias bloom"},
  {11, 12, "The ground starts to freeze"},
  {11, 17, "Daffodils bloom"},
  {11, 22, "Rainbows hide"},
  {11, 27, "North wind strips the leaves"},
  {12,  2, "Tachibana leaves start to yellow"},
  {12,  7, "Cold sets in, winter begins"},
  {12, 12, "Bears settle into their dens"},
  {12, 17, "Salmon swim upstream"},
  {12, 22, "Self-heal sprouts"},
  {12, 27, "Deer shed their antlers"},
};
#define NUM_KO 72
#define KO_NEW_YEAR 7  // index of Feb 4, season 1

// SEASON, what nature's doing, "62 OF 72".
static bool showKo(long nowEpoch) {
  if (nowEpoch < CLOCK_VALID) return false;
  time_t now = (time_t)nowEpoch;
  struct tm t;
  localtime_r(&now, &t);
  int i = 0;
  while (i + 1 < NUM_KO && (KO[i + 1].month < t.tm_mon + 1 ||
                            (KO[i + 1].month == t.tm_mon + 1 && KO[i + 1].day <= t.tm_mday))) i++;
  showHeader(center8("SEASON"));
  showFadeFrame(KO[i].what, 2000);
  showFrame(center8(String((i - KO_NEW_YEAR + NUM_KO) % NUM_KO + 1) + " OF 72"), 2000);
  return true;
}

const Feed microSeasonsFeed = {"season", showKo, nullptr, nullptr, 0};

#include "feeds/feed.h"

//  __  __             _        ___    ____        _ _
// |  \/  | __ _  __ _(_) ___  ( _ )  | __ )  __ _| | |
// | |\/| |/ _` |/ _` | |/ __| / _ \  |  _ \ / _` | | |
// | |  | | (_| | (_| | | (__ | (_) | | |_) | (_| | | |
// |_|  |_|\__,_|\__, |_|\___| \___/  |____/ \__,_|_|_|
//               |___/
//
// No feed -- a random answer from the table, scrambled in like the loading
// clock, then marqueed. Plain ASCII only (the 14-segment font has no curly
// quotes or en dashes).
const char *const MAGIC8_ANSWERS[] = {  // upbeat or silly only -- no doom
  "It is certain.",
  "It is decidedly so.",
  "Without a doubt.",
  "Yes - definitely.",
  "You may rely on it.",
  "As I see it, yes.",
  "Most likely.",
  "Outlook good.",
  "Yes.",
  "Signs point to yes.",
  "Reply hazy, try again.",
  "Ask again later.",
  "Better not tell you now.",
  "Cannot predict now.",
  "Concentrate and ask again.",
  "Do I look like Google?",
  "Try bribing me first.",
  "The future is blurry; buy more snacks.",
  "The universe shrugged.",
  "The answer you seek is behind you.",
  "Dodge left.",
  "The stars are quiet today.",
  "Ask the cat instead.",
  "Not in my job description.",
  "Check under your bed.",
  "It is written, but in cursive.",
  "The simulation is lagging.",
  "A pigeon knows the truth.",
  "Shhh, they are listening.",
  "The shadow says yes.",
  "Manifest harder.",
  "Ask me after I've had my coffee.",
  "Reply pending a cash transfer.",
  "The answer is locked behind a paywall.",
  "That sounds like a problem for future you.",
  "Let's pretend you never asked that.",
  "I'd rather not get involved in this drama.",
  "That's a definite 'meh'.",
  "Don't ask me, I'm just a toy.",
  "Your destiny is currently out of office.",
  "Your future is a bit of a question mark.",
  "Does it look like I have a crystal ball? Wait, don't answer that.",
  "I answered this yesterday. Keep up.",
  // upbeat
  "The stars say go for it.",
  "Yes, and it'll be great.",
  "Absolutely. Treat yourself.",
  "All signs point to pizza.",
  "Today's your day.",
  "Fortune favors you.",
  "Big yes energy.",
  "The cosmos approves.",
  "Lucky you - yes.",
  "Green lights all the way.",
  "Yes, with sprinkles.",
  "The vibes are immaculate.",
  "Odds are in your favor.",
  "A happy surprise is coming.",
  "Smooth sailing ahead.",
  "The universe is rooting for you.",
  "Trust your gut. It's right.",
  "Good things are on the way.",
  "Definitely. Bring snacks.",
  "The dice have spoken: yes.",
  // mysterious
  "The moon knows, but won't say.",
  "Ask again at midnight.",
  "The answer arrives on the next F train.",
  "Somewhere, a cat already knows.",
  "The fog lifts by Thursday.",
  "Seek the one with the umbrella.",
  "A stranger holds the answer.",
  "Follow the pigeons.",
  "The tea leaves are blushing.",
  "Whisper it to the East River.",
  "The mists part... it's a yes.",
  "Three crows say yes.",
  "The cards are face down. For now.",
  "An old friend will tell you.",
  "The tide turns in your favor.",
  "The answer is in your pocket.",
  "Listen to the radiator.",
  "Ask the moon tonight.",
  "The spirits are giggling. Good sign.",
  "The crystal ball says: soon.",
  "It hums with possibility.",
  "Count to three, then decide.",
  "The owl nods.",
  "Look up. The answer is on a rooftop.",
  "The wind changes at noon.",
};
#define NUM_MAGIC8_ANSWERS (sizeof(MAGIC8_ANSWERS) / sizeof(MAGIC8_ANSWERS[0]))

static bool showMagic8(long) {
  slideIn("<8-BALL>");
  for (int i = 0; i < 2; i++) {  // pulse: fade in, fade out, twice
    fadeBrightnessBoth(BRIGHT_FULL, 30);
    fadeBrightnessBoth(0, 30);
  }
  showNoiseFrame(MAGIC8_ANSWERS[random(NUM_MAGIC8_ANSWERS)], 1500);
  return true;
}

const Feed magic8Feed = {"magic 8", showMagic8, nullptr, nullptr, 0};

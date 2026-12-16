#include "feeds/feed.h"

//  ____  _     _ _                       _
// |  _ \| |__ (_) | ___  ___  ___  _ __ | |__  _   _
// | |_) | '_ \| | |/ _ \/ __|/ _ \| '_ \| '_ \| | | |
// |  __/| | | | | | (_) \__ \ (_) | |_) | | | | |_| |
// |_|   |_| |_|_|_|\___/|___/\___/| .__/|_| |_|\__, |
//                                 |_|          |___/
//
// The philosopher's name, then a short quote of theirs. Picked from Wikiquote
// and Quotable, leaving out the famous misattributions ("We are what we
// repeatedly do" is Will Durant's, "I know that I know nothing" a paraphrase).
// Socrates' lines mostly come to us through Plato and Diogenes Laertius.
struct PhiloQuote {
  const char *who;
  const char *text;
};

const PhiloQuote PHILO_QUOTES[] = {
  {"Socrates", "The unexamined life is not worth living."},
  {"Socrates", "I neither know nor think that I know."},
  {"Socrates", "No evil can happen to a good man, either in life or after death."},
  {"Socrates", "Philosophy begins in wonder."},
  {"Socrates", "There is only one good, knowledge, and one evil, ignorance."},
  {"Socrates", "Those who want fewest things are nearest to the gods."},
  {"Socrates", "How many things I have no need of!"},
  {"Socrates", "I am not an Athenian or a Greek, but a citizen of the world."},
  {"Socrates", "Bad men live that they may eat and drink, whereas good men eat and drink that they may live."},
  {"Socrates", "Anyone who holds a true opinion without understanding is like a blind man on the right road."},
  {"Socrates", "False words are not only evil in themselves, but they infect the soul with evil."},
  {"Socrates", "There is no greater evil one can suffer than to hate reasonable discourse."},
  {"Socrates", "One should never do wrong in return, no matter how one has been wronged."},
  {"Socrates", "The hour of departure has arrived, and we go our ways - I to die, and you to live. Which is better God only knows."},
  {"Socrates", "Crito, we owe a cock to Asclepius. Pay it and do not neglect it."},
  {"Socrates", "The man who eats with the greatest appetite has the least need of delicacies."},

  {"Plato", "The beginning is the most important part of the work."},
  {"Plato", "At the touch of love everyone becomes a poet."},
  {"Plato", "I shall assume that your silence gives consent."},
  {"Plato", "No one should be discouraged who can make constant progress, even though it be slow."},
  {"Plato", "Friends have all things in common."},
  {"Plato", "May I consider the wise man rich."},
  {"Plato", "Grant that I may be beautiful inside."},
  {"Plato", "Perception and knowledge could never be the same."},
  {"Plato", "There are three classes of men: lovers of wisdom, lovers of honor, lovers of gain."},
  {"Plato", "Wisdom alone is the science of other sciences."},
  {"Plato", "Knowledge acquired under compulsion obtains no hold on the mind."},
  {"Plato", "The punishment of the wise who refuse to take part in government is to live under the government of worse men."},
  {"Plato", "Pleasure, the greatest incitement to evil."},
  {"Plato", "The very rich are not good."},
  {"Plato", "Excess generally causes reaction, and produces a change in the opposite direction."},

  {"Aristotle", "All men by nature desire to know."},
  {"Aristotle", "Man is by nature a political animal."},
  {"Aristotle", "One swallow does not make a summer."},
  {"Aristotle", "Nature does nothing in vain."},
  {"Aristotle", "For the things we have to learn before we can do, we learn by doing."},
  {"Aristotle", "What it lies in our power to do, it lies in our power not to do."},
  {"Aristotle", "Hope is the dream of a waking man."},
  {"Aristotle", "A friend is one soul abiding in two bodies."},
  {"Aristotle", "Without friends no one would choose to live, though he had all other goods."},
  {"Aristotle", "Wit is cultured insolence."},
  {"Aristotle", "Evils draw men together."},
  {"Aristotle", "Misfortune shows those who are not really friends."},
  {"Aristotle", "Change in all things is sweet."},
  {"Aristotle", "We are busy that we may have leisure, and make war that we may live in peace."},
  {"Aristotle", "The roots of education are bitter, but the fruit is sweet."},
  {"Aristotle", "Homer has taught all other poets the art of telling lies skillfully."},
  {"Aristotle", "A convincing impossibility is preferable to an unconvincing possibility."},
  {"Aristotle", "A whole is that which has beginning, middle, and end."},
  {"Aristotle", "The whole is something besides the parts."},
  {"Aristotle", "Liars, when they speak the truth, are not believed."},
  {"Aristotle", "The least initial deviation from the truth is multiplied later a thousandfold."},
  {"Aristotle", "Our characters are the result of our conduct."},
  {"Aristotle", "Poetry is finer and more philosophical than history."},
  {"Aristotle", "Piety requires us to honor truth above our friends."},

  {"Spinoza", "All things excellent are as difficult as they are rare."},
  {"Spinoza", "I have laboured carefully, not to mock, lament, or execrate human actions, but to understand them."},
  {"Spinoza", "Peace is not mere absence of war, but is a virtue that springs from force of character."},
  {"Spinoza", "A free man thinks of death least of all things; and his wisdom is a meditation not of death but of life."},
  {"Spinoza", "We feel and know that we are eternal."},
  {"Spinoza", "God, or Nature."},
  {"Spinoza", "Extreme pride or dejection indicates extreme ignorance of self."},
  {"Spinoza", "My purpose is to explain, not the meaning of words, but the nature of things."},
  {"Spinoza", "Truth is a standard both of itself and of falsity."},
  {"Spinoza", "Nature is satisfied with little; and if she is, I am also."},
  {"Spinoza", "He who seeks equality between unequals seeks an absurdity."},
  {"Spinoza", "He who tries to determine everything by law will foment crime rather than lessen it."},
  {"Spinoza", "Men conceive of men not as they are, but as they themselves would like them to be."},
  {"Spinoza", "If slavery, barbarism and desolation are to be called peace, men can have no worse misfortune."},
  {"Spinoza", "One truth cannot conflict with another."},
};
#define NUM_PHILO_QUOTES (sizeof(PHILO_QUOTES) / sizeof(PHILO_QUOTES[0]))

static bool showPhilosophy(long) {
  const PhiloQuote &q = PHILO_QUOTES[random(NUM_PHILO_QUOTES)];
  String who = q.who;
  if (who.length() <= 8) showHeader(center8(who));
  else scrollAcross(who);  // Aristotle is one column too wide
  showFadeFrame(q.text, 1500);
  return true;
}

const Feed philosophyFeed = {"philosophy", showPhilosophy, nullptr, nullptr, 0};

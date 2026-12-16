#include "feeds/feed.h"

//  __  __       _   _        ___        _
// |  \/  | __ _| |_| |__    / _ \ _   _(_)____
// | |\/| |/ _` | __| '_ \  | | | | | | | |_  /
// | |  | | (_| | |_| | | | | |_| | |_| | |/ /
// |_|  |_|\__,_|\__|_| |_|  \__\_\\__,_|_/___|
//
// MATHQUIZ, the kind of problem, the problem, a pause to guess, then the
// answer slides in after it. Times tables and division stick to 1-12, addition and
// subtraction to 0-200 (never negative); PRIME? pits a two-digit prime against
// a two-digit odd number that isn't one, then shows what the other factors to.
static bool isPrime(int n) {
  if (n < 2) return false;
  for (int d = 2; d * d <= n; d++) if (n % d == 0) return false;
  return true;
}

// A random odd two-digit number that is (or isn't) prime.
static int oddTwoDigit(bool prime) {
  int n;
  do n = 2 * random(5, 50) + 1; while (isPrime(n) != prime);
  return n;
}

// "7 X 8", or "200+200" when the spaces won't fit in 8 columns.
static String quizProblem(int a, const char *op, int b) {
  String spaced = String(a) + " " + op + " " + String(b);
  return spaced.length() <= 8 ? spaced : String(a) + op + String(b);
}

static bool showMathQuiz(long) {
  showHeader("MATHQUIZ");
  String kind, problem, answer, note;
  int a = random(1, 13), b = random(1, 13);
  switch (random(5)) {
    case 0:
      kind = "MULTIPLY", problem = quizProblem(a, "X", b), answer = String(a * b);
      break;
    case 1:
      kind = "DIVISION", problem = quizProblem(a * b, "/", b), answer = String(a);
      break;
    case 2:
      a = random(0, 201), b = random(0, 201);
      kind = "ADDITION", problem = quizProblem(a, "+", b), answer = String(a + b);
      break;
    case 3:
      a = random(0, 201), b = random(0, 201);
      if (a < b) std::swap(a, b);
      kind = "SUBTRACT", problem = quizProblem(a, "-", b), answer = String(a - b);
      break;
    default: {
      int prime = oddTwoDigit(true), odd = oddTwoDigit(false), d = 3;
      while (odd % d) d += 2;
      kind = "PRIME?";
      problem = random(2) ? String(prime) + " or " + odd : String(odd) + " or " + prime;
      answer = String(prime);
      note = String(odd) + "=" + d + "X" + (odd / d);  // "51=3X17"
      break;
    }
  }
  showFrame(center8(kind), 1300);
  showFrame(center8(problem), 1500);
  for (int i = 0; i < 2; i++) {  // about 7s to think
    pulse();
    delay(1000);
  }
  showFrame(center8("= " + answer), 4000);
  if (note.length()) showFrame(center8(note), 3500);
  return true;
}

const Feed mathQuizFeed = {"math quiz", showMathQuiz, nullptr, nullptr, 0};

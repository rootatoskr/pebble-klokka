#include "words_core.h"

#include <stdio.h>

static const char *const ONES[LANGUAGE_COUNT][20] = {
    {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve",
     "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"},
    {"", "en", "to", "tre", "fire", "fem", "seks", "sju", "åtte", "ni", "ti", "elleve", "tolv", "tretten",
     "fjorten", "femten", "seksten", "sytten", "atten", "nitten"},
};

static const char *const TENS[LANGUAGE_COUNT][6] = {
    {"", "", "twenty", "thirty", "forty", "fifty"},
    {"", "", "tjue", "tretti", "førti", "femti"},
};

static const char *prv_unit(Language language, int number) {
  return number % 10 == 0 ? "" : ONES[language][number % 10];
}

static void prv_hour(Words *words, Language language, int hour) {
  words->long_hour = false;
  if (language == LANGUAGE_NORWEGIAN && hour == 0) {
    hour = 12;
  }
  if (language == LANGUAGE_NORWEGIAN && hour == 1) {
    snprintf(words->hour, WORDS_LINE_SIZE, "ett");
  } else if (hour < 20) {
    snprintf(words->hour, WORDS_LINE_SIZE, "%s", ONES[language][hour]);
  } else {
    words->long_hour = language == LANGUAGE_ENGLISH && hour > 20;
    snprintf(words->hour, WORDS_LINE_SIZE, "%s%s%s", TENS[language][hour / 10], words->long_hour ? " " : "",
             prv_unit(language, hour));
  }
}

static void prv_minutes(Words *words, Language language, bool is_24h, int minute) {
  char *first = words->minutes[0];
  char *second = words->minutes[1];
  second[0] = '\0';
  if (minute == 0) {
    const char *english = is_24h ? "hundred" : "o'clock";
    snprintf(first, WORDS_LINE_SIZE, "%s", language == LANGUAGE_ENGLISH ? english : "");
  } else if (minute < 10) {
    snprintf(first, WORDS_LINE_SIZE, "%s%s", language == LANGUAGE_ENGLISH ? "oh " : "", ONES[language][minute]);
  } else if (minute < 20) {
    snprintf(first, WORDS_LINE_SIZE, "%s", ONES[language][minute]);
  } else if (language == LANGUAGE_ENGLISH) {
    snprintf(first, WORDS_LINE_SIZE, "%s", TENS[language][minute / 10]);
    snprintf(second, WORDS_LINE_SIZE, "%s", prv_unit(language, minute));
  } else {
    snprintf(first, WORDS_LINE_SIZE, "%s%s", TENS[language][minute / 10], prv_unit(language, minute));
  }
}

void words_from_time(Words *words, Language language, bool is_24h, int hour, int minute) {
  if (!is_24h) {
    hour = hour % 12 == 0 ? 12 : hour % 12;
  }
  prv_hour(words, language, hour);
  prv_minutes(words, language, is_24h, minute);
}

#pragma once

#include <stdbool.h>

#include "language_core.h"

#define WORDS_LINE_SIZE 16
#define WORDS_MINUTE_LINES 2

typedef struct {
  char hour[WORDS_LINE_SIZE];
  // The second line is empty when one is enough, and both are at a full hour in Norwegian.
  char minutes[WORDS_MINUTE_LINES][WORDS_LINE_SIZE];
  // Two words in the hour line ("twenty three"), too wide for the main font.
  bool long_hour;
} Words;

// ``hour`` is 0-23 and ``minute`` 0-59 whatever the format.
void words_from_time(Words *words, Language language, bool is_24h, int hour, int minute);

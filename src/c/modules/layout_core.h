#pragma once

#include <stdbool.h>

#include "language_core.h"
#include "words_core.h"

#define LAYOUT_LINE_COUNT (1 + WORDS_MINUTE_LINES)

typedef enum {
  STYLE_CLASSIC,
  STYLE_SPLIT,
  STYLE_BANNER,
  STYLE_COUNT
} Style;

// A bar across the whole width of the screen; absent when its height is 0.
typedef struct {
  int y;
  int h;
} Bar;

typedef struct {
  // The first row below the letters that have no tail: the hour, then the minutes.
  int baselines[LAYOUT_LINE_COUNT];
  Bar date;
  Bar hour;
} Layout;

// Places everything into the top ``height`` rows of the screen; Quick View takes the rest.
void layout_make(Layout *layout, Style style, Language language, bool show_date, int screen_h, int height);

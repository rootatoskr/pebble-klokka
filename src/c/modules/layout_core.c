#include "layout_core.h"

#define MAX_PITCH 54
#define DESCENT 9

typedef enum {
  SCREEN_FULL,
  SCREEN_QUICK_VIEW,
  SCREEN_COUNT
} Screen;

// How far the tallest letters of a line rise above the baseline.
typedef struct {
  int hour;
  int minutes;
} Ascent;

typedef struct {
  // The top of the date bar between the hour and the minutes; 0 if the bar is at the bottom.
  int date_y[LANGUAGE_COUNT][SCREEN_COUNT];
  // The bar behind the hour at the top of the screen and the baseline on it; 0 if there is none.
  int hour_bar_h[SCREEN_COUNT];
  int hour_baseline[SCREEN_COUNT];
  // Rows left empty above the date bar at the bottom.
  int date_gap[SCREEN_COUNT];
  Ascent ascent[LANGUAGE_COUNT];
} StyleData;

// Lower with Quick View, so the tail of a "g" in the last line does not touch the bar.
static const int DATE_H[SCREEN_COUNT] = {34, 32};

static const StyleData STYLES[STYLE_COUNT] = {
    [STYLE_CLASSIC] = {
        .date_gap = {0, 2},
        .ascent = {{36, 36}, {36, 36}},
    },
    [STYLE_SPLIT] = {
        .date_y = {{71, 48}, {97, 68}},
        .ascent = {{32, 30}, {36, 34}},
    },
    [STYLE_BANNER] = {
        .hour_bar_h = {56, 48},
        .hour_baseline = {41, 37},
        .ascent = {{32, 30}, {36, 34}},
    },
};

// Centers ``count`` lines between the rows ``top`` and ``bottom``.
static void prv_place_lines(int *baselines, int count, int ascent, int top, int bottom) {
  int space = bottom - top;
  int pitch = space / count < MAX_PITCH ? space / count : MAX_PITCH;
  int first = top + (space - pitch * (count - 1) - ascent - DESCENT) / 2 + ascent;
  for (int i = 0; i < count; i++) {
    baselines[i] = first + pitch * i;
  }
}

void layout_make(Layout *layout, Style style, Language language, bool show_date, int screen_h, int height) {
  Screen screen = height < screen_h ? SCREEN_QUICK_VIEW : SCREEN_FULL;
  const StyleData *data = &STYLES[style];
  if (!show_date && data->date_y[language][screen]) {
    data = &STYLES[STYLE_CLASSIC];
  }
  Ascent ascent = data->ascent[language];
  int date_y = data->date_y[language][screen];
  // Norwegian minutes are always one line.
  int minute_lines = language == LANGUAGE_ENGLISH ? WORDS_MINUTE_LINES : 1;

  *layout = (Layout){.hour = {0, data->hour_bar_h[screen]}};
  int bottom = height;
  if (show_date) {
    layout->date = (Bar){date_y ? date_y : height - DATE_H[screen], DATE_H[screen]};
    if (!date_y) {
      bottom = layout->date.y - data->date_gap[screen];
    }
  }

  if (date_y) {
    prv_place_lines(layout->baselines, 1, ascent.hour, 0, date_y);
    prv_place_lines(layout->baselines + 1, minute_lines, ascent.minutes, date_y + layout->date.h, bottom);
  } else if (layout->hour.h) {
    layout->baselines[0] = data->hour_baseline[screen];
    prv_place_lines(layout->baselines + 1, minute_lines, ascent.minutes, layout->hour.h, bottom);
  } else {
    prv_place_lines(layout->baselines, 1 + minute_lines, ascent.hour, 0, bottom);
  }
}

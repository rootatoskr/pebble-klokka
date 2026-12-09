#include <stdio.h>
#include <string.h>

#include "font_ink.h"
#include "layout_core.h"
#include "mark_core.h"
#include "runner.h"

#define SCREEN_W 200
#define SCREEN_H 228
#define QUICK_VIEW_H 169
#define MARGIN_X 4
// WED 10 MAR W10 in Gothic 28 Bold.
#define WIDEST_DATE 162
#define DATE_H 34
#define QUICK_VIEW_DATE_H 32
#define MIN_CORNER_GAP 3

static int prv_is(Style style, Language language, bool show_date, int height, int hour, int first, int second,
                  int date_y, int date_h, int hour_h) {
  Layout l;
  layout_make(&l, style, language, show_date, SCREEN_H, height);
  bool lines = l.baselines[0] == hour && l.baselines[1] == first && (second == 0 || l.baselines[2] == second);
  bool bars = l.date.h == date_h && (date_h == 0 || l.date.y == date_y) && l.hour.h == hour_h && l.hour.y == 0;
  if (!lines || !bars) {
    printf("got %d/%d/%d date %d+%d hour %d\n", l.baselines[0], l.baselines[1], l.baselines[2], l.date.y, l.date.h,
           l.hour.h);
  }
  return lines && bars;
}

static void test_classic(void) {
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_ENGLISH, true, SCREEN_H, 56, 110, 164, 194, 34, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_ENGLISH, true, QUICK_VIEW_H, 36, 81, 126, 137, 32, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_ENGLISH, false, SCREEN_H, 73, 127, 181, 0, 0, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_ENGLISH, false, QUICK_VIEW_H, 44, 98, 152, 0, 0, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_NORWEGIAN, true, SCREEN_H, 83, 137, 0, 194, 34, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_NORWEGIAN, true, QUICK_VIEW_H, 54, 108, 0, 137, 32, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_NORWEGIAN, false, SCREEN_H, 100, 154, 0, 0, 0, 0));
  CHECK(prv_is(STYLE_CLASSIC, LANGUAGE_NORWEGIAN, false, QUICK_VIEW_H, 71, 125, 0, 0, 0, 0));
}

static void test_split(void) {
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_ENGLISH, true, SCREEN_H, 47, 150, 204, 71, 34, 0));
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_ENGLISH, true, QUICK_VIEW_H, 35, 113, 157, 48, 32, 0));
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_NORWEGIAN, true, SCREEN_H, 62, 192, 0, 97, 34, 0));
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_NORWEGIAN, true, QUICK_VIEW_H, 47, 147, 0, 68, 32, 0));
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_ENGLISH, false, SCREEN_H, 73, 127, 181, 0, 0, 0));
  CHECK(prv_is(STYLE_SPLIT, LANGUAGE_NORWEGIAN, false, QUICK_VIEW_H, 71, 125, 0, 0, 0, 0));
}

static void test_banner(void) {
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_ENGLISH, true, SCREEN_H, 41, 108, 162, 194, 34, 56));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_ENGLISH, true, QUICK_VIEW_H, 37, 81, 125, 137, 32, 48));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_ENGLISH, false, SCREEN_H, 41, 125, 179, 0, 0, 56));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_ENGLISH, false, QUICK_VIEW_H, 37, 92, 146, 0, 0, 48));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_NORWEGIAN, true, SCREEN_H, 41, 137, 0, 194, 34, 56));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_NORWEGIAN, true, QUICK_VIEW_H, 37, 105, 0, 137, 32, 48));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_NORWEGIAN, false, SCREEN_H, 41, 154, 0, 0, 0, 56));
  CHECK(prv_is(STYLE_BANNER, LANGUAGE_NORWEGIAN, false, QUICK_VIEW_H, 37, 121, 0, 0, 0, 48));
}

// The size of a whole line; a letter that is not in the font fails the test.
static Ink prv_measure(const char *text, const Ink *font) {
  Ink line = {0};
  while (*text) {
    const Ink *ink = font;
    while (ink->letter && strncmp(text, ink->letter, strlen(ink->letter)) != 0) {
      ink++;
    }
    CHECK(ink->letter != NULL);
    if (!ink->letter) {
      break;
    }
    line.ascent = ink->ascent > line.ascent ? ink->ascent : line.ascent;
    line.descent = ink->descent > line.descent ? ink->descent : line.descent;
    line.advance += ink->advance;
    text += strlen(ink->letter);
  }
  return line;
}

// Walks down the screen: every line and bar must start below the previous one with a gap.
static void prv_check(const Layout *l, const Words *words, int height, int *min_gap) {
  bool date_in_middle = l->date.h && l->date.y < l->baselines[1];
  int row = 0;
  for (int i = 0; i < LAYOUT_LINE_COUNT; i++) {
    const char *text = i == 0 ? words->hour : words->minutes[i - 1];
    if (!*text) {
      continue;
    }
    Ink line = prv_measure(text, i > 0 ? REGULAR_42_INK : words->long_hour ? BOLD_36_INK : BOLD_44_INK);
    CHECK(MARGIN_X + line.advance <= SCREEN_W);
    int gap = l->baselines[i] - line.ascent - row;
    CHECK(gap >= 1);
    *min_gap = gap < *min_gap ? gap : *min_gap;
    row = l->baselines[i] + line.descent;
    int edge = 0;
    if (i == 0 && l->hour.h) {
      edge = l->hour.h;
      gap = edge - row;
      row = edge;
    } else if (i == 0 && date_in_middle) {
      edge = l->date.y;
      gap = edge - row;
      row = edge + l->date.h;
    }
    if (edge) {
      CHECK(gap >= 1);
      *min_gap = gap < *min_gap ? gap : *min_gap;
    }
  }
  int gap = (l->date.h && !date_in_middle ? l->date.y : height) - row;
  CHECK(gap >= 1);
  *min_gap = gap < *min_gap ? gap : *min_gap;
}

static void prv_check_icon(const Mark *mark) {
  for (int y = 0; y < mark->icon_h; y++) {
    CHECK((int)strlen(mark->icon[y]) == mark->icon_w);
  }
}

static void test_marks_on_bar(void) {
  prv_check_icon(&MARK_ON_BAR);
  prv_check_icon(&MARK_ON_SCREEN);
  int date_right = (SCREEN_W + WIDEST_DATE) / 2;
  CHECK(MARK_ON_BAR.margin >= 2);
  CHECK(SCREEN_W - MARK_ON_BAR.margin - MARK_ON_BAR.icon_w - date_right >= 3);
  CHECK((QUICK_VIEW_DATE_H - MARK_ON_BAR.icon_h) / 2 >= 4);
}

// The empty columns between the triangle of a lost phone and what ends before the column ``right``
// in a row, which is counted from the bottom; the whole screen if the triangle is not in the row.
static int prv_corner_gap(int corner, int row_from_bottom, int right) {
  int width = corner - row_from_bottom;
  return width > 0 ? SCREEN_W - width - right : SCREEN_W;
}

// The last letter of the widest dates, measured in the emulator: the column after it in every row,
// the farthest of all digits. The lowest rows are those of the flat "2" in WED 24 MAR W12.
static const int DATE_RIGHT[] = {179, 179, 180, 180, 180, 180, 180, 180, 180,
                                 180, 180, 181, 181, 181, 180, 180, 180, 180};

static int prv_min_date_gap(int corner, int bar_h) {
  int rows = sizeof(DATE_RIGHT) / sizeof(DATE_RIGHT[0]);
  int top = (bar_h - rows) / 2;
  int min_gap = SCREEN_W;
  for (int i = 0; i < rows; i++) {
    int gap = prv_corner_gap(corner, bar_h - 1 - top - i, DATE_RIGHT[i]);
    min_gap = gap < min_gap ? gap : min_gap;
  }
  return min_gap;
}

static void test_corner_on_bar(void) {
  CHECK(prv_min_date_gap(MARK_ON_BAR.corner, DATE_H) >= MIN_CORNER_GAP);
  CHECK(prv_min_date_gap(MARK_ON_BAR.corner, QUICK_VIEW_DATE_H) >= MIN_CORNER_GAP);
  // It is the biggest one.
  CHECK(prv_min_date_gap(MARK_ON_BAR.corner + 1, QUICK_VIEW_DATE_H) < MIN_CORNER_GAP);
}

// Without the date the marks must not touch any line of the time, whichever they are.
static void test_marks_without_date(void) {
  static const int heights[] = {SCREEN_H, QUICK_VIEW_H};
  int icon_space = MARK_ON_SCREEN.margin + MARK_ON_SCREEN.icon_w;
  int icon_rows = MARK_ON_SCREEN.margin + MARK_ON_SCREEN.icon_h;
  int checked = 0;
  int min_gap = SCREEN_W;
  for (int style = 0; style < STYLE_COUNT; style++) {
    for (int state = 0; state < 8; state++) {
      Language language = (Language)(state & 1);
      int height = heights[state >> 2];
      Layout l;
      layout_make(&l, (Style)style, language, false, SCREEN_H, height);
      for (int t = 0; t < 1440; t++) {
        Words words;
        words_from_time(&words, language, state & 2, t / 60, t % 60);
        for (int i = 0; i < LAYOUT_LINE_COUNT; i++) {
          const char *text = i == 0 ? words.hour : words.minutes[i - 1];
          Ink line = prv_measure(text, i > 0 ? REGULAR_42_INK : words.long_hour ? BOLD_36_INK : BOLD_44_INK);
          int right = MARGIN_X + line.advance;
          int bottom = *text ? l.baselines[i] + line.descent : 0;
          CHECK(bottom < height - icon_rows || right < SCREEN_W - icon_space);
          for (int row = bottom - line.descent - line.ascent; row < bottom; row++) {
            int gap = prv_corner_gap(MARK_ON_SCREEN.corner, height - 1 - row, right);
            CHECK(gap >= MIN_CORNER_GAP);
            min_gap = gap < min_gap ? gap : min_gap;
          }
        }
        checked++;
      }
    }
  }
  CHECK(checked == 1440 * 8 * STYLE_COUNT);
  printf("%d layouts without the date checked with the marks, at least %d px to the corner\n", checked, min_gap);
}

static void test_every_minute_fits(void) {
  static const int heights[] = {SCREEN_H, QUICK_VIEW_H};
  int checked = 0;
  for (int style = 0; style < STYLE_COUNT; style++) {
    int min_gap = SCREEN_H;
    for (int state = 0; state < 16; state++) {
      Language language = (Language)(state & 1);
      bool is_24h = state & 2;
      bool show_date = state & 4;
      int height = heights[state >> 3];
      Layout layout;
      layout_make(&layout, (Style)style, language, show_date, SCREEN_H, height);
      for (int t = 0; t < 1440; t++) {
        Words words;
        words_from_time(&words, language, is_24h, t / 60, t % 60);
        prv_check(&layout, &words, height, &min_gap);
        checked++;
      }
    }
    printf("style %d: the smallest gap is %d px\n", style, min_gap);
  }
  CHECK(checked == 1440 * 16 * STYLE_COUNT);
  printf("%d layouts checked (1440 minutes x 2 languages x 2 formats x date x Quick View x %d styles)\n", checked,
         STYLE_COUNT);
}

void run_layout_core_tests(void) {
  RUN(test_classic);
  RUN(test_split);
  RUN(test_banner);
  RUN(test_every_minute_fits);
  RUN(test_marks_on_bar);
  RUN(test_corner_on_bar);
  RUN(test_marks_without_date);
}

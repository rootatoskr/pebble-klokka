#pragma once

// The marks of a lost phone: at the right edge of the date bar, or bigger in the lower right
// corner of the screen when there is no date.
typedef struct {
  // The icon, with ``#`` for a pixel, and the rows and columns left empty at its right and below
  // it; on the bar it is centered vertically instead.
  const char *const *icon;
  int icon_w;
  int icon_h;
  int margin;
  // The legs of the triangle.
  int corner;
} Mark;

extern const Mark MARK_ON_BAR;
extern const Mark MARK_ON_SCREEN;

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Colors are in the format of ``GColor8.argb``: two bits each of alpha, red, green and blue.
#define COLOR_BLACK 0xC0
#define COLOR_WHITE 0xFF

typedef enum {
  ACCENT_WHITE,
  ACCENT_RED,
  ACCENT_ORANGE,
  ACCENT_YELLOW,
  ACCENT_GREEN,
  ACCENT_CYAN,
  ACCENT_BLUE,
  ACCENT_PINK,
  ACCENT_COUNT
} Accent;

// The accent as it is in the dark theme, or a darker one that is visible in the light theme.
uint8_t color_accent(Accent accent, bool dark);
// Relative luminance as in WCAG, from 0 to 10000.
int color_luminance(uint8_t color);
// Black or white, whichever has more contrast with ``background``.
uint8_t color_text_over(uint8_t background);

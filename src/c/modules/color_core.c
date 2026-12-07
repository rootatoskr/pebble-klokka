#include "color_core.h"

typedef struct {
  uint8_t dark;
  uint8_t light;
} AccentColors;

static const AccentColors ACCENTS[ACCENT_COUNT] = {
    [ACCENT_WHITE] = {COLOR_WHITE, COLOR_BLACK},
    [ACCENT_RED] = {0xF0, 0xE0},  // Red, DarkCandyAppleRed
    [ACCENT_GREEN] = {0xCC, 0xC4},  // Green, DarkGreen
    [ACCENT_BLUE] = {0xCB, 0xC6},  // VividCerulean, CobaltBlue
    [ACCENT_PURPLE] = {0xE7, 0xE2},  // LavenderIndigo, Purple
};

uint8_t color_accent(Accent accent, bool dark) {
  return dark ? ACCENTS[accent].dark : ACCENTS[accent].light;
}

uint8_t color_lost_hour_text(bool dark) {
  return dark ? COLOR_LIGHT_GRAY : COLOR_DARK_GRAY;
}

// The other gray than that of the text: it is far enough from every accent.
uint8_t color_lost_hour_bar(bool dark) {
  return dark ? COLOR_DARK_GRAY : COLOR_LIGHT_GRAY;
}

int color_luminance(uint8_t color) {
  // The linear light of the four levels a channel can have: 0, 85, 170, 255.
  static const int linear[] = {0, 908, 4020, 10000};
  return (2126 * linear[color >> 4 & 3] + 7152 * linear[color >> 2 & 3] + 722 * linear[color & 3]) / 10000;
}

uint8_t color_text_over(uint8_t background) {
  // Contrast is (lighter + 500) / (darker + 500); black and white give the same at 1791.
  return color_luminance(background) > 1791 ? COLOR_BLACK : COLOR_WHITE;
}

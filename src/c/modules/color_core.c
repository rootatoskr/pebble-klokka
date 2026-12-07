#include "color_core.h"

typedef struct {
  uint8_t dark;
  uint8_t light;
} AccentColors;

static const AccentColors ACCENTS[ACCENT_COUNT] = {
    [ACCENT_WHITE] = {COLOR_WHITE, COLOR_BLACK},
    [ACCENT_RED] = {0xF0, 0xE0},  // Red, DarkCandyAppleRed
    [ACCENT_ORANGE] = {0xF4, 0xE4},  // Orange, WindsorTan
    [ACCENT_YELLOW] = {0xFC, 0xD4},  // Yellow, ArmyGreen
    [ACCENT_GREEN] = {0xCC, 0xC4},  // Green, DarkGreen
    [ACCENT_CYAN] = {0xCF, 0xC5},  // Cyan, MidnightGreen
    [ACCENT_BLUE] = {0xDB, 0xC6},  // PictonBlue, CobaltBlue
    [ACCENT_PINK] = {0xF6, 0xE1},  // BrilliantRose, JazzberryJam
};

uint8_t color_accent(Accent accent, bool dark) {
  return dark ? ACCENTS[accent].dark : ACCENTS[accent].light;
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

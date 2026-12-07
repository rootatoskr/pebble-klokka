#include "color_core.h"
#include "runner.h"

// WCAG contrast times ten.
static int prv_contrast(uint8_t a, uint8_t b) {
  int x = color_luminance(a) + 500;
  int y = color_luminance(b) + 500;
  return x > y ? 10 * x / y : 10 * y / x;
}

static void test_text_over(void) {
  CHECK(color_text_over(COLOR_BLACK) == COLOR_WHITE);
  CHECK(color_text_over(COLOR_WHITE) == COLOR_BLACK);
  CHECK(color_text_over(0xF0) == COLOR_BLACK);  // Red
  CHECK(color_text_over(0xC3) == COLOR_WHITE);  // Blue
  for (int color = 0xC0; color <= 0xFF; color++) {
    uint8_t text = color_text_over(color);
    uint8_t other = text == COLOR_BLACK ? COLOR_WHITE : COLOR_BLACK;
    CHECK(prv_contrast(text, color) >= prv_contrast(other, color));
  }
}

static void test_accents(void) {
  CHECK(color_accent(ACCENT_WHITE, true) == COLOR_WHITE);
  CHECK(color_accent(ACCENT_WHITE, false) == COLOR_BLACK);
  for (int dark = 0; dark < 2; dark++) {
    for (int a = 0; a < ACCENT_COUNT; a++) {
      uint8_t accent = color_accent(a, dark);
      CHECK(prv_contrast(accent, dark ? COLOR_BLACK : COLOR_WHITE) >= 45);
      CHECK(prv_contrast(accent, color_text_over(accent)) >= 45);
      CHECK(color_text_over(accent) == (dark ? COLOR_BLACK : COLOR_WHITE));
      for (int b = 0; b < a; b++) {
        CHECK(color_accent(b, dark) != accent);
      }
    }
  }
}

void run_color_core_tests(void) {
  RUN(test_text_over);
  RUN(test_accents);
}

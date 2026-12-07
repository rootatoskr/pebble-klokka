#include <math.h>
#include <stdio.h>

#include "color_core.h"
#include "runner.h"

#define PI 3.14159265358979323846
#define MIN_DISTANCE 20

typedef struct {
  double l;
  double a;
  double b;
} Lab;

typedef struct {
  int r;
  int g;
  int b;
} Rgb;

// How the display shows the accents, from the color correction of ``pebble screenshot``: paler
// than the colors themselves. By theme, light first.
static const Rgb SEEN[2][ACCENT_COUNT] = {
    {{0, 0, 0}, {153, 53, 63}, {43, 74, 44}, {22, 99, 141}, {149, 86, 148}},
    {{255, 255, 255}, {227, 84, 98}, {142, 227, 145}, {76, 180, 219}, {149, 135, 213}},
};

static const char *const NAMES[ACCENT_COUNT] = {"White", "Red", "Green", "Blue", "Purple"};

// WCAG contrast times ten.
static int prv_contrast(uint8_t a, uint8_t b) {
  int x = color_luminance(a) + 500;
  int y = color_luminance(b) + 500;
  return x > y ? 10 * x / y : 10 * y / x;
}

static double prv_linear(int value) {
  double v = value / 255.0;
  return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}

static double prv_lab_f(double t) {
  return t > 216.0 / 24389 ? cbrt(t) : (24389.0 / 27 * t + 16) / 116;
}

static double prv_seen_luminance(Rgb c) {
  return 0.2126 * prv_linear(c.r) + 0.7152 * prv_linear(c.g) + 0.0722 * prv_linear(c.b);
}

static double prv_seen_contrast(Rgb a, Rgb b) {
  double x = prv_seen_luminance(a) + 0.05;
  double y = prv_seen_luminance(b) + 0.05;
  return x > y ? x / y : y / x;
}

static Lab prv_lab(Rgb c) {
  double r = prv_linear(c.r);
  double g = prv_linear(c.g);
  double b = prv_linear(c.b);
  double x = prv_lab_f((0.4124564 * r + 0.3575761 * g + 0.1804375 * b) / 0.95047);
  double y = prv_lab_f(0.2126729 * r + 0.7151522 * g + 0.0721750 * b);
  double z = prv_lab_f((0.0193339 * r + 0.1191920 * g + 0.9503041 * b) / 1.08883);
  return (Lab){116 * y - 16, 500 * (x - y), 200 * (y - z)};
}

static Rgb prv_rgb(uint8_t color) {
  return (Rgb){(color >> 4 & 3) * 85, (color >> 2 & 3) * 85, (color & 3) * 85};
}

static double prv_rad(double degrees) {
  return degrees * PI / 180;
}

static double prv_hue(double a, double b) {
  if (a == 0 && b == 0) {
    return 0;
  }
  double hue = atan2(b, a) * 180 / PI;
  return hue < 0 ? hue + 360 : hue;
}

// CIEDE2000, in the notation of Sharma, Wu and Dalal.
static double prv_distance(Lab p, Lab q) {
  double c7 = pow((hypot(p.a, p.b) + hypot(q.a, q.b)) / 2, 7);
  double g = 1 + 0.5 * (1 - sqrt(c7 / (c7 + pow(25, 7))));
  double c1 = hypot(p.a * g, p.b);
  double c2 = hypot(q.a * g, q.b);
  double h1 = prv_hue(p.a * g, p.b);
  double h2 = prv_hue(q.a * g, q.b);
  double dh = h2 - h1;
  double h = (h1 + h2) / 2;
  if (c1 * c2 == 0) {
    dh = 0;
    h = h1 + h2;
  } else if (fabs(dh) > 180) {
    dh += dh > 0 ? -360 : 360;
    h += h1 + h2 < 360 ? 180 : -180;
  }
  double l = (p.l + q.l) / 2;
  double c = (c1 + c2) / 2;
  double t = 1 - 0.17 * cos(prv_rad(h - 30)) + 0.24 * cos(prv_rad(2 * h)) + 0.32 * cos(prv_rad(3 * h + 6)) -
             0.2 * cos(prv_rad(4 * h - 63));
  double l50 = (l - 50) * (l - 50);
  double dl = (q.l - p.l) / (1 + 0.015 * l50 / sqrt(20 + l50));
  double dc = (c2 - c1) / (1 + 0.045 * c);
  double dhue = 2 * sqrt(c1 * c2) * sin(prv_rad(dh / 2)) / (1 + 0.015 * c * t);
  double turn = (h - 275) / 25;
  double rt = -2 * sqrt(pow(c, 7) / (pow(c, 7) + pow(25, 7))) * sin(prv_rad(60 * exp(-turn * turn)));
  return sqrt(dl * dl + dc * dc + dhue * dhue + rt * dc * dhue);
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

static void test_accent_contrast(void) {
  CHECK(color_accent(ACCENT_WHITE, true) == COLOR_WHITE);
  CHECK(color_accent(ACCENT_WHITE, false) == COLOR_BLACK);
  for (int dark = 0; dark < 2; dark++) {
    for (int a = 0; a < ACCENT_COUNT; a++) {
      uint8_t accent = color_accent(a, dark);
      CHECK(prv_contrast(accent, dark ? COLOR_BLACK : COLOR_WHITE) >= 45);
      CHECK(prv_contrast(accent, color_text_over(accent)) >= 45);
      CHECK(color_text_over(accent) == (dark ? COLOR_BLACK : COLOR_WHITE));
      double seen = prv_seen_luminance(SEEN[dark][a]) + 0.05;
      CHECK((dark ? seen / 0.05 : 1.05 / seen) >= 4.5);
    }
  }
}

// Pairs from the paper of Sharma, Wu and Dalal.
static void test_distance_formula(void) {
  CHECK(fabs(prv_distance((Lab){50, 2.6772, -79.7751}, (Lab){50, 0, -82.7485}) - 2.0425) < 0.0001);
  CHECK(fabs(prv_distance((Lab){50, 2.5, 0}, (Lab){73, 25, -18}) - 27.1492) < 0.0001);
  CHECK(fabs(prv_distance((Lab){60.2574, -34.0099, 36.2677}, (Lab){60.4626, -34.1751, 39.4387}) - 1.2644) < 0.0001);
  CHECK(fabs(prv_distance((Lab){2.0776, 0.0795, -1.1350}, (Lab){0.9033, -0.0636, -0.5514}) - 0.9082) < 0.0001);
}

static void test_accent_distance(void) {
  for (int dark = 1; dark >= 0; dark--) {
    for (int a = 0; a < ACCENT_COUNT; a++) {
      for (int b = a + 1; b < ACCENT_COUNT; b++) {
        double own = prv_distance(prv_lab(prv_rgb(color_accent(a, dark))), prv_lab(prv_rgb(color_accent(b, dark))));
        double seen = prv_distance(prv_lab(SEEN[dark][a]), prv_lab(SEEN[dark][b]));
        CHECK(own >= MIN_DISTANCE);
        CHECK(seen >= MIN_DISTANCE);
        printf("%s %s - %s: %.1f, on the display %.1f\n", dark ? "dark" : "light", NAMES[a], NAMES[b], own, seen);
      }
    }
  }
}

// The gray hour of a lost phone against the usual one and the background.
static void test_lost_hour(void) {
  const Rgb seen_dark_gray = {84, 84, 84};
  const Rgb seen_light_gray = {171, 171, 171};
  for (int dark = 0; dark < 2; dark++) {
    uint8_t background = dark ? COLOR_BLACK : COLOR_WHITE;
    uint8_t usual = dark ? COLOR_WHITE : COLOR_BLACK;
    uint8_t text = color_lost_hour_text(dark);
    uint8_t bar = color_lost_hour_bar(dark);
    Rgb seen_text = text == COLOR_LIGHT_GRAY ? seen_light_gray : seen_dark_gray;
    Rgb seen_bar = bar == COLOR_LIGHT_GRAY ? seen_light_gray : seen_dark_gray;

    CHECK(prv_contrast(text, background) >= 45);
    CHECK(prv_seen_contrast(seen_text, prv_rgb(background)) >= 4.5);
    double own = prv_distance(prv_lab(prv_rgb(text)), prv_lab(prv_rgb(usual)));
    double seen = prv_distance(prv_lab(seen_text), prv_lab(prv_rgb(usual)));
    CHECK(own >= MIN_DISTANCE);
    // LightGray is the only gray that is readable on black, and the display shows it 19.7 from white.
    CHECK(seen >= (dark ? 19.7 : MIN_DISTANCE));
    printf("%s gray hour: %.2f, on the display %.2f\n", dark ? "dark" : "light", own, seen);

    uint8_t over = color_text_over(bar);
    CHECK(prv_contrast(over, bar) >= 45);
    CHECK(prv_seen_contrast(prv_rgb(over), seen_bar) >= 4.5);
    for (int a = 0; a < ACCENT_COUNT; a++) {
      own = prv_distance(prv_lab(prv_rgb(bar)), prv_lab(prv_rgb(color_accent(a, dark))));
      seen = prv_distance(prv_lab(seen_bar), prv_lab(SEEN[dark][a]));
      CHECK(own >= MIN_DISTANCE);
      CHECK(seen >= MIN_DISTANCE);
      printf("%s gray bar - %s: %.1f, on the display %.1f\n", dark ? "dark" : "light", NAMES[a], own, seen);
    }
  }
}

void run_color_core_tests(void) {
  RUN(test_text_over);
  RUN(test_accent_contrast);
  RUN(test_distance_formula);
  RUN(test_accent_distance);
  RUN(test_lost_hour);
}

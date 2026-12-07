#include "main_window.h"

#include <pebble.h>

#include "../modules/color_core.h"
#include "../modules/date_core.h"
#include "../modules/layout_core.h"
#include "../modules/phone_link.h"
#include "../modules/settings.h"
#include "../modules/week_core.h"
#include "../modules/words_core.h"

#define MARGIN_X 4
// The text box of a line and its baseline in the main fonts.
#define LINE_BOX_H 60
#define LINE_BASELINE 44
// What the smaller font of a long hour is lowered by to stand on the same baseline.
#define LONG_HOUR_DROP 8
// The top of the date's text box from the middle of the bar.
#define DATE_TEXT_Y -19
// The mark of a lost phone is at the right edge of the date bar, or of the screen's bottom.
#define MARK_W 24
#define MARK_NO_DATE_H 23
#define ICON_W 9
#define ICON_H 15
#define ICON_MARGIN 4
#define CORNER_SIZE 12
#define OUTLINE_W 2

// The Bluetooth sign with a slash.
static const char *const ICON[ICON_H] = {
    "#........",
    ".#..#....",
    ".#..##...",
    "..#.#.#..",
    ".##.#..#.",
    "..###.#..",
    "...###...",
    "....#....",
    "...###...",
    "..#.###..",
    ".#..#.##.",
    "....#.#..",
    "....##.#.",
    "....#..#.",
    "........#",
};

static Window *s_window;
static TextLayer *s_line_layers[LAYOUT_LINE_COUNT];
static Layer *s_hour_bar;
static Layer *s_date_bar;
static TextLayer *s_date_layer;
static Layer *s_mark_layer;
static GFont s_bold_font;
static GFont s_long_hour_font;
static GFont s_light_font;

static Words s_words;
static char s_date[DATE_SIZE];

static GColor s_background;
static GColor s_foreground;
static GColor s_accent;
static GColor s_on_accent;
static GColor s_hour_bar_color;
static bool s_date_outlined;
static bool s_hour_gray;

// The height of the screen above Timeline Quick View.
static int prv_visible_height(void) {
  return layer_get_unobstructed_bounds(window_get_root_layer(s_window)).size.h;
}

static void prv_color_hour(void) {
  bool on_bar = layer_get_frame(s_hour_bar).size.h > 0;
  bool dark = settings_get(SETTING_THEME) == THEME_DARK;
  GColor bar = s_accent;
  GColor text = s_foreground;
  if (s_hour_gray) {
    bar.argb = color_lost_hour_bar(dark);
    text.argb = color_lost_hour_text(dark);
  }
  if (on_bar) {
    text.argb = color_text_over(bar.argb);
  }
  s_hour_bar_color = bar;
  layer_mark_dirty(s_hour_bar);
  text_layer_set_text_color(s_line_layers[0], text);
}

// Places everything into the top ``height`` pixels of the screen.
static void prv_layout(int height) {
  GSize size = layer_get_bounds(window_get_root_layer(s_window)).size;
  Layout layout;
  layout_make(&layout, settings_get(SETTING_STYLE), settings_get(SETTING_LANGUAGE), settings_get(SETTING_SHOW_DATE),
              size.h, height);
  for (int i = 0; i < LAYOUT_LINE_COUNT; i++) {
    int y = layout.baselines[i] - LINE_BASELINE;
    if (i == 0 && s_words.long_hour) {
      y += LONG_HOUR_DROP;
    }
    layer_set_frame(text_layer_get_layer(s_line_layers[i]), GRect(MARGIN_X, y, size.w - MARGIN_X, LINE_BOX_H));
  }
  layer_set_frame(s_hour_bar, GRect(0, layout.hour.y, size.w, layout.hour.h));
  prv_color_hour();
  layer_set_frame(s_date_bar, GRect(0, layout.date.y, size.w, layout.date.h));
  layer_set_hidden(s_date_bar, layout.date.h == 0);
  int date_y = layout.date.h / 2 + DATE_TEXT_Y;
  layer_set_frame(text_layer_get_layer(s_date_layer), GRect(0, date_y, size.w, layout.date.h - date_y));
  Bar mark = layout.date.h ? layout.date : (Bar){height - MARK_NO_DATE_H, MARK_NO_DATE_H};
  layer_set_frame(s_mark_layer, GRect(size.w - MARK_W, mark.y, MARK_W, mark.h));
}

static void prv_layout_now(void) {
  prv_layout(prv_visible_height());
}

static void prv_set_line(int index, char *shown, const char *text) {
  if (strcmp(shown, text) != 0) {
    strcpy(shown, text);
    text_layer_set_text(s_line_layers[index], shown);
  }
}

static void prv_show_time(struct tm *now) {
  Words words;
  words_from_time(&words, settings_get(SETTING_LANGUAGE), clock_is_24h_style(), now->tm_hour, now->tm_min);
  if (words.long_hour != s_words.long_hour) {
    s_words.long_hour = words.long_hour;
    text_layer_set_font(s_line_layers[0], words.long_hour ? s_long_hour_font : s_bold_font);
    prv_layout_now();
  }
  prv_set_line(0, s_words.hour, words.hour);
  for (int i = 0; i < WORDS_MINUTE_LINES; i++) {
    prv_set_line(i + 1, s_words.minutes[i], words.minutes[i]);
  }

  char date[DATE_SIZE];
  int week = settings_get(SETTING_SHOW_WEEK) ? week_number(now->tm_year + 1900, now->tm_yday, now->tm_wday) : 0;
  date_format(date, sizeof(date), settings_get(SETTING_LANGUAGE), now->tm_wday, now->tm_mday, now->tm_mon, week);
  if (strcmp(s_date, date) != 0) {
    strcpy(s_date, date);
    text_layer_set_text(s_date_layer, s_date);
  }
}

static void prv_tick(struct tm *now, TimeUnits units_changed) {
  prv_show_time(now);
}

// Quick View slides in over the screen: make room before it starts and take the room back after it
// has gone, so it never covers anything.
static void prv_unobstructed_will_change(GRect final_area, void *context) {
  if (final_area.size.h < prv_visible_height()) {
    prv_layout(final_area.size.h);
  }
}

static void prv_unobstructed_did_change(void *context) {
  prv_layout_now();
}

static void prv_draw_hour_bar(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(ctx, s_hour_bar_color);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
}

static void prv_draw_date_bar(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(ctx, s_accent);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
  if (s_date_outlined) {
    graphics_context_set_fill_color(ctx, s_background);
    graphics_fill_rect(ctx, grect_crop(layer_get_bounds(layer), OUTLINE_W), 0, GCornerNone);
  }
}

static void prv_draw_mark(Layer *layer, GContext *ctx) {
  GSize size = layer_get_bounds(layer).size;
  GColor color = settings_get(SETTING_SHOW_DATE) ? s_on_accent : s_accent;
  graphics_context_set_fill_color(ctx, color);
  graphics_context_set_stroke_color(ctx, color);
  if (settings_get(SETTING_PHONE_LOST) == PHONE_LOST_CORNER) {
    for (int i = 1; i <= CORNER_SIZE; i++) {
      graphics_fill_rect(ctx, GRect(size.w - i, size.h - CORNER_SIZE + i - 1, i, 1), 0, GCornerNone);
    }
    return;
  }
  GPoint origin = GPoint(size.w - ICON_MARGIN - ICON_W, (size.h - ICON_H) / 2);
  for (int y = 0; y < ICON_H; y++) {
    for (int x = 0; x < ICON_W; x++) {
      if (ICON[y][x] == '#') {
        graphics_draw_pixel(ctx, GPoint(origin.x + x, origin.y + y));
      }
    }
  }
}

void main_window_show_phone_link(void) {
  int mode = phone_link_is_lost() ? settings_get(SETTING_PHONE_LOST) : PHONE_LOST_OFF;
  s_hour_gray = mode == PHONE_LOST_HOUR;
  prv_color_hour();
  s_date_outlined = mode == PHONE_LOST_OUTLINE && settings_get(SETTING_SHOW_DATE);
  text_layer_set_text_color(s_date_layer, s_date_outlined ? s_accent : s_on_accent);
  layer_mark_dirty(s_date_bar);
  layer_set_hidden(s_mark_layer, mode == PHONE_LOST_OFF || s_hour_gray || s_date_outlined);
  layer_mark_dirty(s_mark_layer);
}

static void prv_apply_theme(void) {
  bool dark = settings_get(SETTING_THEME) == THEME_DARK;
  s_background = dark ? GColorBlack : GColorWhite;
  s_foreground = dark ? GColorWhite : GColorBlack;
  s_accent.argb = color_accent(settings_get(SETTING_ACCENT), dark);
  s_on_accent.argb = color_text_over(s_accent.argb);
  window_set_background_color(s_window, s_background);
  // The hour gets its color with the layout: it may stand on a bar.
  for (int i = 1; i < LAYOUT_LINE_COUNT; i++) {
    text_layer_set_text_color(s_line_layers[i], s_foreground);
  }
  main_window_show_phone_link();
}

void main_window_apply_settings(void) {
  prv_apply_theme();
  prv_layout_now();
  time_t now = time(NULL);
  prv_show_time(localtime(&now));
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);

  s_bold_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BOLD_44));
  s_long_hour_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BOLD_36));
  s_light_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_LIGHT_44));

  s_hour_bar = layer_create(GRectZero);
  layer_set_update_proc(s_hour_bar, prv_draw_hour_bar);
  layer_add_child(root, s_hour_bar);

  for (int i = 0; i < LAYOUT_LINE_COUNT; i++) {
    s_line_layers[i] = text_layer_create(GRectZero);
    text_layer_set_background_color(s_line_layers[i], GColorClear);
    text_layer_set_font(s_line_layers[i], i == 0 ? s_bold_font : s_light_font);
    layer_add_child(root, text_layer_get_layer(s_line_layers[i]));
  }

  s_date_bar = layer_create(GRectZero);
  layer_set_update_proc(s_date_bar, prv_draw_date_bar);
  layer_add_child(root, s_date_bar);

  s_date_layer = text_layer_create(GRectZero);
  text_layer_set_background_color(s_date_layer, GColorClear);
  text_layer_set_font(s_date_layer, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  layer_add_child(s_date_bar, text_layer_get_layer(s_date_layer));

  s_mark_layer = layer_create(GRectZero);
  layer_set_update_proc(s_mark_layer, prv_draw_mark);
  layer_add_child(root, s_mark_layer);

  main_window_apply_settings();
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick);
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){
      .will_change = prv_unobstructed_will_change,
      .did_change = prv_unobstructed_did_change,
  }, NULL);
}

static void prv_window_unload(Window *window) {
  unobstructed_area_service_unsubscribe();
  tick_timer_service_unsubscribe();
  layer_destroy(s_mark_layer);
  text_layer_destroy(s_date_layer);
  layer_destroy(s_date_bar);
  for (int i = 0; i < LAYOUT_LINE_COUNT; i++) {
    text_layer_destroy(s_line_layers[i]);
  }
  layer_destroy(s_hour_bar);
  fonts_unload_custom_font(s_bold_font);
  fonts_unload_custom_font(s_long_hour_font);
  fonts_unload_custom_font(s_light_font);
}

void main_window_push(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
      .load = prv_window_load,
      .unload = prv_window_unload,
  });
  window_stack_push(s_window, false);
}

void main_window_deinit(void) {
  window_destroy(s_window);
}

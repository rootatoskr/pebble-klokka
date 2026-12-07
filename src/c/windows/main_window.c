#include "main_window.h"

#include <pebble.h>

#include "../modules/date_core.h"
#include "../modules/settings.h"
#include "../modules/words_core.h"

#define MARGIN_X 4
#define LINE_COUNT (1 + WORDS_MINUTE_LINES)
// The distance between lines: at least the tallest and the deepest letter together.
#define LINE_MIN_PITCH 45
#define LINE_MAX_PITCH 54
// The text box of a line and the empty space above the tallest letter in it.
#define LINE_BOX_H 60
#define LINE_BOX_TOP 8
// What the smaller font of a long hour is lowered by to stand on the same baseline.
#define LONG_HOUR_DROP 8
#define DATE_H 34
// Lower with Quick View, so the tail of a "g" in the last line does not touch the bar.
#define DATE_QUICK_VIEW_H 32
#define DATE_TEXT_Y -2

static Window *s_window;
static TextLayer *s_line_layers[LINE_COUNT];
static Layer *s_date_bar;
static TextLayer *s_date_layer;
static GFont s_bold_font;
static GFont s_long_hour_font;
static GFont s_light_font;

static Words s_words;
static char s_date[DATE_SIZE];

static GColor s_background;
static GColor s_foreground;

static int prv_line_count(void) {
  return settings_get()->language == LANGUAGE_ENGLISH ? LINE_COUNT : LINE_COUNT - 1;
}

// The height of the screen above Timeline Quick View.
static int prv_visible_height(void) {
  return layer_get_unobstructed_bounds(window_get_root_layer(s_window)).size.h;
}

// Places everything into the top ``height`` pixels of the screen.
static void prv_layout(int height) {
  GRect bounds = layer_get_bounds(window_get_root_layer(s_window));
  int text_h = settings_get()->show_date ? height - DATE_H : height;
  int pitch = text_h / prv_line_count();
  if (pitch > LINE_MAX_PITCH) {
    pitch = LINE_MAX_PITCH;
  }
  // Letters take LINE_MIN_PITCH of each line, the rest is the gap between the lines.
  int top = (text_h - pitch * (prv_line_count() - 1) - LINE_MIN_PITCH) / 2;
  for (int i = 0; i < LINE_COUNT; i++) {
    int y = top + pitch * i - LINE_BOX_TOP;
    if (i == 0 && s_words.long_hour) {
      y += LONG_HOUR_DROP;
    }
    layer_set_frame(text_layer_get_layer(s_line_layers[i]), GRect(MARGIN_X, y, bounds.size.w - MARGIN_X, LINE_BOX_H));
  }
  int date_h = height < bounds.size.h ? DATE_QUICK_VIEW_H : DATE_H;
  layer_set_frame(s_date_bar, GRect(0, height - date_h, bounds.size.w, date_h));
  int date_y = DATE_TEXT_Y - (DATE_H - date_h) / 2;
  layer_set_frame(text_layer_get_layer(s_date_layer), GRect(0, date_y, bounds.size.w, date_h - date_y));
  layer_set_hidden(s_date_bar, !settings_get()->show_date);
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
  words_from_time(&words, settings_get()->language, clock_is_24h_style(), now->tm_hour, now->tm_min);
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
  date_format(date, sizeof(date), settings_get()->language, now->tm_wday, now->tm_mday, now->tm_mon);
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

static void prv_draw_date_bar(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(ctx, s_foreground);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
}

static void prv_apply_theme(void) {
  bool dark = settings_get()->theme == THEME_DARK;
  s_background = dark ? GColorBlack : GColorWhite;
  s_foreground = dark ? GColorWhite : GColorBlack;
  window_set_background_color(s_window, s_background);
  for (int i = 0; i < LINE_COUNT; i++) {
    text_layer_set_text_color(s_line_layers[i], s_foreground);
  }
  text_layer_set_text_color(s_date_layer, s_background);
  layer_mark_dirty(s_date_bar);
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

  for (int i = 0; i < LINE_COUNT; i++) {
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
  text_layer_destroy(s_date_layer);
  layer_destroy(s_date_bar);
  for (int i = 0; i < LINE_COUNT; i++) {
    text_layer_destroy(s_line_layers[i]);
  }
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

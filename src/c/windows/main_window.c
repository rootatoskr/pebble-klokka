#include "main_window.h"

#include <pebble.h>

static Window *s_window;

void main_window_push(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_stack_push(s_window, false);
}

void main_window_deinit(void) {
  window_destroy(s_window);
}

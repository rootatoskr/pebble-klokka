#include <pebble.h>

#include "modules/settings.h"
#include "windows/main_window.h"

static void prv_init(void) {
  settings_init(main_window_apply_settings);
  main_window_push();
}

static void prv_deinit(void) {
  main_window_deinit();
  settings_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}

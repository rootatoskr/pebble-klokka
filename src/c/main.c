#include <pebble.h>

#include "modules/phone_link.h"
#include "modules/settings.h"
#include "windows/main_window.h"

static void prv_init(void) {
  settings_init(main_window_apply_settings);
  phone_link_init(main_window_show_phone_link);
  main_window_push();
}

static void prv_deinit(void) {
  main_window_deinit();
  phone_link_deinit();
  settings_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}

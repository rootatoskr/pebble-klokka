#include "phone_link.h"

static bool s_connected;
static PhoneLinkHandler s_handler;

static void prv_changed(bool connected) {
  s_connected = connected;
  s_handler();
}

#ifdef FAKE_PHONE_LINK
// The emulator cannot lose the phone, so a tap switches the state.
static void prv_tap(AccelAxisType axis, int32_t direction) {
  prv_changed(!s_connected);
}
#endif

void phone_link_init(PhoneLinkHandler handler) {
  s_handler = handler;
  s_connected = connection_service_peek_pebble_app_connection();
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = prv_changed});
#ifdef FAKE_PHONE_LINK
  accel_tap_service_subscribe(prv_tap);
#endif
#ifdef FAKE_PHONE_LOST
  s_connected = false;
#endif
}

void phone_link_deinit(void) {
#ifdef FAKE_PHONE_LINK
  accel_tap_service_unsubscribe();
#endif
  connection_service_unsubscribe();
}

bool phone_link_is_lost(void) {
  return !s_connected;
}

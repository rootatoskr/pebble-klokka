#pragma once

#include <pebble.h>

typedef void (*PhoneLinkHandler)(void);

void phone_link_init(PhoneLinkHandler handler);
void phone_link_deinit(void);
bool phone_link_is_lost(void);

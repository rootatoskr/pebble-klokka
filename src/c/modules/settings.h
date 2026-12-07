#pragma once

#include <pebble.h>

#include "language_core.h"

typedef enum {
  THEME_DARK,
  THEME_LIGHT,
  THEME_COUNT
} Theme;

typedef struct {
  Language language;
  Theme theme;
  bool show_date;
} Settings;

typedef void (*SettingsChangeHandler)(void);

void settings_init(SettingsChangeHandler handler);
void settings_deinit(void);
const Settings *settings_get(void);

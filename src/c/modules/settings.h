#pragma once

#include <pebble.h>

// In the order of the persist keys; new ones go to the end.
typedef enum {
  SETTING_LANGUAGE,
  SETTING_THEME,
  SETTING_SHOW_DATE,
  SETTING_STYLE,
  SETTING_ACCENT,
  SETTING_SHOW_WEEK,
  SETTING_COUNT
} Setting;

typedef enum {
  THEME_DARK,
  THEME_LIGHT,
  THEME_COUNT
} Theme;

typedef void (*SettingsChangeHandler)(void);

void settings_init(SettingsChangeHandler handler);
void settings_deinit(void);
int settings_get(Setting setting);

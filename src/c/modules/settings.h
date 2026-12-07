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
  SETTING_PHONE_LOST,
  SETTING_COUNT
} Setting;

typedef enum {
  THEME_DARK,
  THEME_LIGHT,
  THEME_COUNT
} Theme;

// How to show that the phone is disconnected.
typedef enum {
  PHONE_LOST_OFF,
  PHONE_LOST_ICON,
  PHONE_LOST_CORNER,
  PHONE_LOST_OUTLINE,
  PHONE_LOST_HOUR,
  PHONE_LOST_COUNT
} PhoneLost;

typedef void (*SettingsChangeHandler)(void);

void settings_init(SettingsChangeHandler handler);
void settings_deinit(void);
int settings_get(Setting setting);

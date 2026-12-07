#include "settings.h"

#define SCHEMA 1
#define FIELD_COUNT 3
#define TUPLE_COUNT (FIELD_COUNT + 1)

enum {
  PERSIST_SCHEMA = 1,
  PERSIST_LANGUAGE,
  PERSIST_THEME,
  PERSIST_SHOW_DATE
};

static Settings s_settings = {
    .language = LANGUAGE_ENGLISH,
    .theme = THEME_DARK,
    .show_date = true,
};
static SettingsChangeHandler s_handler;

static void prv_apply(uint32_t persist_key, int32_t value) {
  if (value < 0) {
    return;
  }
  if (persist_key == PERSIST_LANGUAGE && value < LANGUAGE_COUNT) {
    s_settings.language = (Language)value;
  } else if (persist_key == PERSIST_THEME && value < THEME_COUNT) {
    s_settings.theme = (Theme)value;
  } else if (persist_key == PERSIST_SHOW_DATE && value <= 1) {
    s_settings.show_date = value == 1;
  }
}

static void prv_load(void) {
  if (persist_read_int(PERSIST_SCHEMA) != SCHEMA) {
    return;
  }
  for (uint32_t key = PERSIST_LANGUAGE; key <= PERSIST_SHOW_DATE; key++) {
    if (persist_exists(key)) {
      prv_apply(key, persist_read_int(key));
    }
  }
}

static void prv_save(void) {
  persist_write_int(PERSIST_LANGUAGE, s_settings.language);
  persist_write_int(PERSIST_THEME, s_settings.theme);
  persist_write_int(PERSIST_SHOW_DATE, s_settings.show_date);
  persist_write_int(PERSIST_SCHEMA, SCHEMA);
}

// The watch is the source of truth: it answers every message with all the settings it has.
static void prv_send(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) {
    return;
  }
  dict_write_int32(out, MESSAGE_KEY_LANGUAGE, s_settings.language);
  dict_write_int32(out, MESSAGE_KEY_THEME, s_settings.theme);
  dict_write_int32(out, MESSAGE_KEY_SHOW_DATE, s_settings.show_date);
  app_message_outbox_send();
}

static void prv_apply_tuple(DictionaryIterator *iter, uint32_t message_key, uint32_t persist_key) {
  Tuple *tuple = dict_find(iter, message_key);
  // PebbleKit JS sends every number as a 4-byte integer.
  if (tuple && tuple->type == TUPLE_INT && tuple->length == sizeof(int32_t)) {
    prv_apply(persist_key, tuple->value->int32);
  }
}

static void prv_received(DictionaryIterator *iter, void *context) {
  Settings before = s_settings;
  prv_apply_tuple(iter, MESSAGE_KEY_LANGUAGE, PERSIST_LANGUAGE);
  prv_apply_tuple(iter, MESSAGE_KEY_THEME, PERSIST_THEME);
  prv_apply_tuple(iter, MESSAGE_KEY_SHOW_DATE, PERSIST_SHOW_DATE);
  prv_send();
  if (before.language != s_settings.language || before.theme != s_settings.theme ||
      before.show_date != s_settings.show_date) {
    prv_save();
    s_handler();
  }
}

void settings_init(SettingsChangeHandler handler) {
  s_handler = handler;
  prv_load();
  app_message_register_inbox_received(prv_received);
  const uint32_t size = sizeof(int32_t);
  app_message_open(dict_calc_buffer_size(TUPLE_COUNT, size, size, size, size),
                   dict_calc_buffer_size(FIELD_COUNT, size, size, size));
}

void settings_deinit(void) {
  app_message_deregister_callbacks();
}

const Settings *settings_get(void) {
  return &s_settings;
}

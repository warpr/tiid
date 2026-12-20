#include "settings.h"

#include <stdlib.h>
#include <string.h>

// Raise this whenever the Settings struct changes, so that data saved by an older
// version of the watchface is not misread.
#define SETTINGS_VERSION 3

#define PERSIST_KEY_SETTINGS 1

// A message that doesn't fit is dropped.
#define INBOX_SIZE 256

static Settings s_settings;
static SettingsChangedHandler s_changed;

static void prv_load(void) {
  s_settings.version = SETTINGS_VERSION;
  memcpy(s_settings.zones, zones_default, sizeof(s_settings.zones));
  s_settings.night = night_default;

  Settings saved;
  if (persist_get_size(PERSIST_KEY_SETTINGS) == (int)sizeof(saved) &&
      persist_read_data(PERSIST_KEY_SETTINGS, &saved, sizeof(saved)) == (int)sizeof(saved) &&
      saved.version == SETTINGS_VERSION) {
    s_settings = saved;
  }
}

// Reads a whole number from `min` to `max` into `value`. Clay sends the value of a
// select as a string and that of a slider or toggle as an integer. If the setting is
// missing or invalid, `value` is left alone, which keeps the current setting.
static void prv_read_number(DictionaryIterator *message, uint32_t key, int32_t min, int32_t max,
                            uint8_t *value) {
  const Tuple *tuple = dict_find(message, key);
  if (!tuple) {
    return;
  }

  int32_t number = 0;
  bool valid = false;
  if (tuple->type == TUPLE_CSTRING) {
    const char *text = tuple->value->cstring;
    char *end;
    number = strtol(text, &end, 10);
    valid = end != text && *end == '\0';
  } else if (tuple->type == TUPLE_INT || tuple->type == TUPLE_UINT) {
    valid = true;
    switch (tuple->length) {
      case 1: number = tuple->type == TUPLE_INT ? tuple->value->int8 : tuple->value->uint8; break;
      case 2: number = tuple->type == TUPLE_INT ? tuple->value->int16 : tuple->value->uint16; break;
      default: number = tuple->value->int32; break;
    }
  }

  if (!valid || number < min || number > max) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Invalid value for setting %d", (int)key);
    return;
  }
  *value = number;
}

static void prv_inbox_received(DictionaryIterator *message, void *context) {
  Settings received = s_settings;

  const Tuple *zones = dict_find(message, MESSAGE_KEY_ZONES);
  if (zones && (zones->type != TUPLE_CSTRING ||
                !zones_parse(zones->value->cstring, received.zones))) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Invalid zones");
  }
  prv_read_number(message, MESSAGE_KEY_NIGHT_START, 0, 23, &received.night.start_hour);
  prv_read_number(message, MESSAGE_KEY_NIGHT_END, 0, 23, &received.night.end_hour);

  if (memcmp(&received, &s_settings, sizeof(received)) == 0) {
    return;
  }
  s_settings = received;
  if (persist_write_data(PERSIST_KEY_SETTINGS, &s_settings, sizeof(s_settings)) !=
      (int)sizeof(s_settings)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Could not save the settings");
  }
  s_changed();
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Dropped a settings message: %d", (int)reason);
}

void settings_init(SettingsChangedHandler changed) {
  s_changed = changed;
  prv_load();

  app_message_register_inbox_received(prv_inbox_received);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  AppMessageResult result = app_message_open(INBOX_SIZE, APP_MESSAGE_OUTBOX_SIZE_MINIMUM);
  if (result != APP_MSG_OK) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Could not open AppMessage: %d", (int)result);
  }
}

void settings_deinit(void) {
  app_message_deregister_callbacks();
}

const Settings *settings_get(void) {
  return &s_settings;
}

void settings_request(void) {
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) == APP_MSG_OK) {
    dict_write_uint8(message, MESSAGE_KEY_REQUEST_SETTINGS, 1);
    app_message_outbox_send();
  }
}

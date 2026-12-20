#pragma once

// The settings chosen on the phone's settings page. They arrive over AppMessage
// and are saved on the watch, so the phone is only needed to change them.

#include <pebble.h>

#include "night.h"
#include "zones.h"

typedef struct {
  uint8_t version;  // Layout of the saved data; see SETTINGS_VERSION.
  Zone zones[ZONE_COUNT];  // As they were when the phone last sent them.
  Night night;
} Settings;

typedef void (*SettingsChangedHandler)(void);

// Loads the saved settings, or the defaults if there are none, and starts
// listening for new ones. `changed` is called after new settings are saved.
void settings_init(SettingsChangedHandler changed);
void settings_deinit(void);

// The current settings. Always valid; the pointer never changes.
const Settings *settings_get(void);

// Asks the phone for the current settings, as the zones' offsets change with daylight
// saving and the phone may have been out of reach when something was changed.
// Without a phone nothing happens, and the settings stay as they are.
void settings_request(void);

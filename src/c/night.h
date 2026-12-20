#pragma once

// When it counts as night. Both the theme and the health tile follow this, so
// the dark theme always goes with sleep and the light theme with steps. Plain C
// with no Pebble dependencies, so it can be tested on a desktop machine.

#include <stdbool.h>
#include <stdint.h>

// Night runs from `start_hour` until the next `end_hour` (0-23, local time), which
// may be after midnight. If they are the same there is no night.
typedef struct {
  uint8_t start_hour;
  uint8_t end_hour;
} Night;

extern const Night night_default;

// Whether the local hour `hour` (0-23) falls in the night.
bool night_at_hour(Night night, int hour);

// How many hours before the local hour `hour` (0-23) the night last started: 0-23.
int night_hours_since_start(Night night, int hour);

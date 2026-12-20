#pragma once

// When it counts as night. Both the theme and the health tile follow this, so
// the dark theme always goes with sleep and the light theme with steps. Plain C
// with no Pebble dependencies, so it can be tested on a desktop machine.

#include <stdbool.h>

// Night runs from NIGHT_FROM_HOUR until DAY_FROM_HOUR, local time.
#define NIGHT_FROM_HOUR 21
#define DAY_FROM_HOUR 9

// Whether the local hour `hour` (0-23) falls in the night.
bool night_at_hour(int hour);

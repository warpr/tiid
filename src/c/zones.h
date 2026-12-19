#pragma once

// Hardcoded timezones for the outer band. Plain C with no Pebble dependencies,
// so the offset and summer-time logic can be tested on a desktop machine.

#include <stdint.h>

#define ZONE_COUNT 6

typedef struct {
  const char *abbr;  // Current abbreviation, e.g. "PST" or "PDT".
  int offset_hours;  // Current offset from UTC.
  int hour;          // Current local hour in that zone, 0-23.
} ZoneReading;

// Fill `out` with the current reading of every zone at `utc` (seconds since the
// Unix epoch), sorted west to east by current offset. Ties keep table order.
void zones_read(int64_t utc, ZoneReading out[ZONE_COUNT]);

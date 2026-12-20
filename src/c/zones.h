#pragma once

// The time zones in the outer band. The phone works out their labels and current
// offsets (src/pkjs/zones.js). Plain C with no Pebble dependencies, so it can be tested
// on a desktop machine.

#include <stdbool.h>
#include <stdint.h>

#define ZONE_COUNT 6

typedef struct {
  char label[5];  // One to four capitals, e.g. "PST" or "CEST".
  int8_t offset_hours;  // Current offset from UTC.
} Zone;

// Shown until the phone has sent others. These are standard-time offsets.
extern const Zone zones_default[ZONE_COUNT];

// Reads the zones from the phone's message, such as "PST-8 EST-5 UTC0 CET1 GST4 KST9".
// Returns false, leaving `out` alone, unless all of it is valid.
bool zones_parse(const char *text, Zone out[ZONE_COUNT]);

// The local hour (0-23) in `zone` at `utc`, in seconds since the Unix epoch.
int zone_hour(const Zone *zone, int64_t utc);

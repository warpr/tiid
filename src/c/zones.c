#include "zones.h"

#include <stdlib.h>
#include <string.h>

#define MIN_OFFSET_HOURS -12
#define MAX_OFFSET_HOURS 14

const Zone zones_default[ZONE_COUNT] = {
  {"PST", -8}, {"EST", -5}, {"UTC", 0}, {"CET", 1}, {"GST", 4}, {"KST", 9},
};

bool zones_parse(const char *text, Zone out[ZONE_COUNT]) {
  Zone zones[ZONE_COUNT];
  memset(zones, 0, sizeof(zones));

  for (int i = 0; i < ZONE_COUNT; i++) {
    size_t length = 0;
    while (text[length] >= 'A' && text[length] <= 'Z') {
      length++;
    }
    if (length == 0 || length >= sizeof(zones[i].label)) {
      return false;
    }
    memcpy(zones[i].label, text, length);
    text += length;

    // strtol() would also skip spaces and accept a plus sign.
    if (*text != '-' && (*text < '0' || *text > '9')) {
      return false;
    }
    char *end;
    long offset = strtol(text, &end, 10);
    if (end == text || offset < MIN_OFFSET_HOURS || offset > MAX_OFFSET_HOURS) {
      return false;
    }
    zones[i].offset_hours = offset;

    if (*end != (i < ZONE_COUNT - 1 ? ' ' : '\0')) {
      return false;
    }
    text = end + 1;
  }

  memcpy(out, zones, sizeof(zones));
  return true;
}

int zone_hour(const Zone *zone, int64_t utc) {
  return (int)((utc / 3600 + zone->offset_hours + 24) % 24);
}

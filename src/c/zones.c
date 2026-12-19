#include "zones.h"

#define SECONDS_PER_HOUR 3600
#define SECONDS_PER_DAY 86400

typedef enum {
  DST_NONE,
  DST_US,  // Second Sunday in March 02:00 local, to first Sunday in November 02:00 local.
  DST_EU,  // Last Sunday in March 01:00 UTC, to last Sunday in October 01:00 UTC.
} DstRule;

typedef struct {
  const char *std_abbr;
  const char *dst_abbr;
  int std_offset_hours;
  DstRule rule;
} Zone;

// Table order is the tie-break order when offsets are equal.
static const Zone s_zones[ZONE_COUNT] = {
  {"UTC", "UTC", 0, DST_NONE},
  {"PST", "PDT", -8, DST_US},  // San Francisco
  {"EST", "EDT", -5, DST_US},  // Miami
  {"GMT", "BST", 0, DST_EU},   // London
  {"ECT", "ECT", -5, DST_NONE},  // Guayaquil
  {"CET", "CEST", 1, DST_EU},  // Madrid
};

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's algorithm).
static int64_t prv_days_from_civil(int64_t y, int m, int d) {
  y -= m <= 2;
  int64_t era = (y >= 0 ? y : y - 399) / 400;
  int64_t yoe = y - era * 400;
  int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

static int64_t prv_year_from_days(int64_t z) {
  z += 719468;
  int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  int64_t doe = z - era * 146097;
  int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  int64_t mp = (5 * doy + 2) / 153;
  int m = (int)(mp < 10 ? mp + 3 : mp - 9);
  return yoe + era * 400 + (m <= 2);
}

// 0 = Sunday.
static int prv_weekday(int64_t days) {
  int64_t w = (days + 4) % 7;  // 1970-01-01 was a Thursday.
  return (int)(w < 0 ? w + 7 : w);
}

// Days since the epoch of the nth (1-based) Sunday of a month.
static int64_t prv_nth_sunday(int64_t year, int month, int n) {
  int64_t first = prv_days_from_civil(year, month, 1);
  int64_t first_sunday = first + (7 - prv_weekday(first)) % 7;
  return first_sunday + 7 * (n - 1);
}

static int64_t prv_last_sunday(int64_t year, int month) {
  int64_t last = prv_days_from_civil(year + (month == 12), month % 12 + 1, 1) - 1;
  return last - prv_weekday(last);
}

static int prv_is_summer(const Zone *zone, int64_t utc) {
  int64_t year = prv_year_from_days(utc / SECONDS_PER_DAY);
  int64_t start, end;
  switch (zone->rule) {
    case DST_US:
      // 02:00 local standard time, and 02:00 local summer time.
      start = prv_nth_sunday(year, 3, 2) * SECONDS_PER_DAY +
              (2 - zone->std_offset_hours) * SECONDS_PER_HOUR;
      end = prv_nth_sunday(year, 11, 1) * SECONDS_PER_DAY +
            (2 - (zone->std_offset_hours + 1)) * SECONDS_PER_HOUR;
      break;
    case DST_EU:
      start = prv_last_sunday(year, 3) * SECONDS_PER_DAY + 1 * SECONDS_PER_HOUR;
      end = prv_last_sunday(year, 10) * SECONDS_PER_DAY + 1 * SECONDS_PER_HOUR;
      break;
    default:
      return 0;
  }
  return utc >= start && utc < end;
}

void zones_read(int64_t utc, ZoneReading out[ZONE_COUNT]) {
  for (int i = 0; i < ZONE_COUNT; i++) {
    const Zone *zone = &s_zones[i];
    int summer = prv_is_summer(zone, utc);
    int offset = zone->std_offset_hours + summer;
    int64_t local = utc + (int64_t)offset * SECONDS_PER_HOUR;
    int64_t hour = (local / SECONDS_PER_HOUR) % 24;

    ZoneReading reading = {
      .abbr = summer ? zone->dst_abbr : zone->std_abbr,
      .offset_hours = offset,
      .hour = (int)(hour < 0 ? hour + 24 : hour),
    };

    // Insertion sort: stable, so equal offsets keep table order.
    int j = i;
    while (j > 0 && out[j - 1].offset_hours > reading.offset_hours) {
      out[j] = out[j - 1];
      j--;
    }
    out[j] = reading;
  }
}

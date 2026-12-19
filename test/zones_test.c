// Desktop tests for src/c/zones.c. Run with bin/test.

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../src/c/zones.h"

static int s_failures;

static int64_t utc_time(int year, int month, int day, int hour, int min, int sec) {
  struct tm tm = {
    .tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day,
    .tm_hour = hour, .tm_min = min, .tm_sec = sec,
  };
  return (int64_t)timegm(&tm);
}

static void expect(const char *when, int64_t utc, const char *expected) {
  ZoneReading zones[ZONE_COUNT];
  zones_read(utc, zones);

  char actual[64] = "";
  for (int i = 0; i < ZONE_COUNT; i++) {
    char chunk[12];
    snprintf(chunk, sizeof(chunk), "%s%02d %s", i ? " | " : "", zones[i].hour, zones[i].abbr);
    strncat(actual, chunk, sizeof(actual) - strlen(actual) - 1);
  }

  if (strcmp(actual, expected) != 0) {
    printf("FAIL %s\n  expected: %s\n  actual:   %s\n", when, expected, actual);
    s_failures++;
  } else {
    printf("ok   %s: %s\n", when, actual);
  }
}

int main(void) {
  // Winter.
  expect("2026-12-19 09:00 UTC", utc_time(2026, 12, 19, 9, 0, 0),
         "01 PST | 04 EST | 04 ECT | 09 UTC | 09 GMT | 10 CET");
  expect("2026-01-01 03:30 UTC, wraps to previous day", utc_time(2026, 1, 1, 3, 30, 0),
         "19 PST | 22 EST | 22 ECT | 03 UTC | 03 GMT | 04 CET");

  // US spring forward, Sunday 8 March 2026: 02:00 local standard time.
  expect("2026-03-08 06:59:59 UTC, before Miami switches", utc_time(2026, 3, 8, 6, 59, 59),
         "22 PST | 01 EST | 01 ECT | 06 UTC | 06 GMT | 07 CET");
  expect("2026-03-08 07:00 UTC, Miami on EDT", utc_time(2026, 3, 8, 7, 0, 0),
         "23 PST | 02 ECT | 03 EDT | 07 UTC | 07 GMT | 08 CET");
  expect("2026-03-08 09:59:59 UTC, before San Francisco switches", utc_time(2026, 3, 8, 9, 59, 59),
         "01 PST | 04 ECT | 05 EDT | 09 UTC | 09 GMT | 10 CET");
  expect("2026-03-08 10:00 UTC, San Francisco on PDT", utc_time(2026, 3, 8, 10, 0, 0),
         "03 PDT | 05 ECT | 06 EDT | 10 UTC | 10 GMT | 11 CET");

  // EU spring forward, Sunday 29 March 2026: 01:00 UTC.
  expect("2026-03-29 00:59:59 UTC, before EU switches", utc_time(2026, 3, 29, 0, 59, 59),
         "17 PDT | 19 ECT | 20 EDT | 00 UTC | 00 GMT | 01 CET");
  expect("2026-03-29 01:00 UTC, EU summer time", utc_time(2026, 3, 29, 1, 0, 0),
         "18 PDT | 20 ECT | 21 EDT | 01 UTC | 02 BST | 03 CEST");

  // EU fall back, Sunday 25 October 2026: 01:00 UTC.
  expect("2026-10-25 00:59:59 UTC, still EU summer time", utc_time(2026, 10, 25, 0, 59, 59),
         "17 PDT | 19 ECT | 20 EDT | 00 UTC | 01 BST | 02 CEST");
  expect("2026-10-25 01:00 UTC, EU winter time", utc_time(2026, 10, 25, 1, 0, 0),
         "18 PDT | 20 ECT | 21 EDT | 01 UTC | 01 GMT | 02 CET");

  // US fall back, Sunday 1 November 2026: 02:00 local summer time.
  expect("2026-11-01 05:59:59 UTC, Miami still on EDT", utc_time(2026, 11, 1, 5, 59, 59),
         "22 PDT | 00 ECT | 01 EDT | 05 UTC | 05 GMT | 06 CET");
  expect("2026-11-01 06:00 UTC, Miami on EST", utc_time(2026, 11, 1, 6, 0, 0),
         "23 PDT | 01 EST | 01 ECT | 06 UTC | 06 GMT | 07 CET");
  expect("2026-11-01 08:59:59 UTC, San Francisco still on PDT", utc_time(2026, 11, 1, 8, 59, 59),
         "01 PDT | 03 EST | 03 ECT | 08 UTC | 08 GMT | 09 CET");
  expect("2026-11-01 09:00 UTC, San Francisco on PST", utc_time(2026, 11, 1, 9, 0, 0),
         "01 PST | 04 EST | 04 ECT | 09 UTC | 09 GMT | 10 CET");

  // A different year, to check the rules aren't tied to 2026: US switches 14 March 2027.
  expect("2027-03-14 07:00 UTC, Miami on EDT", utc_time(2027, 3, 14, 7, 0, 0),
         "23 PST | 02 ECT | 03 EDT | 07 UTC | 07 GMT | 08 CET");
  expect("2027-03-13 07:00 UTC, a day earlier, still EST", utc_time(2027, 3, 13, 7, 0, 0),
         "23 PST | 02 EST | 02 ECT | 07 UTC | 07 GMT | 08 CET");

  printf(s_failures ? "\n%d FAILED\n" : "\nall passed\n", s_failures);
  return s_failures ? 1 : 0;
}

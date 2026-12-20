// Desktop tests for src/c/date_line.c. Run with bin/test.

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "../src/c/date_line.h"

static int s_failures;

static void expect(int year, int month, int day, const char *expected) {
  struct tm tm = {.tm_year = year - 1900, .tm_mon = month - 1, .tm_mday = day, .tm_hour = 12};
  time_t t = timegm(&tm);
  gmtime_r(&t, &tm);  // Fills in tm_wday and tm_yday.

  char actual[DATE_LINE_SIZE];
  date_line_format(&tm, actual);

  if (strcmp(actual, expected) != 0) {
    printf("FAIL %04d-%02d-%02d\n  expected: %s\n  actual:   %s\n", year, month, day, expected,
           actual);
    s_failures++;
  } else {
    printf("ok   %04d-%02d-%02d: %s\n", year, month, day, actual);
  }
}

int main(void) {
  expect(2026, 12, 20, "W51 SUN 20");
  expect(2026, 12, 30, "W53 WED 30");
  expect(2027, 1, 1, "W53 FRI 1");   // Still in the last week of 2026.
  expect(2027, 1, 4, "W01 MON 4");
  expect(2024, 12, 30, "W01 MON 30");  // Already in the first week of 2025.
  expect(2025, 12, 28, "W52 SUN 28");

  if (s_failures) {
    printf("%d failure(s)\n", s_failures);
    return 1;
  }
  printf("all passed\n");
  return 0;
}

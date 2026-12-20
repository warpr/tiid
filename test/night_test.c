// Desktop tests for src/c/night.c. Run with bin/test.

#include <stdio.h>

#include "../src/c/night.h"

static int s_failures;

static void expect(Night night, int hour, bool expected, int expected_since_start) {
  bool actual = night_at_hour(night, hour);
  int since_start = night_hours_since_start(night, hour);
  bool ok = actual == expected && since_start == expected_since_start;
  printf("%s %d:00-%d:00 at %d:00: %s, started %d hours ago\n", ok ? "ok  " : "FAIL",
         night.start_hour, night.end_hour, hour, actual ? "night" : "day", since_start);
  if (!ok) {
    printf("  expected: %s, %d hours ago\n", expected ? "night" : "day", expected_since_start);
    s_failures++;
  }
}

int main(void) {
  // Across midnight.
  expect(night_default, 0, true, 3);
  expect(night_default, 8, true, 11);
  expect(night_default, 9, false, 12);
  expect(night_default, 12, false, 15);
  expect(night_default, 20, false, 23);
  expect(night_default, 21, true, 0);
  expect(night_default, 23, true, 2);

  // After midnight.
  Night late = {.start_hour = 1, .end_hour = 10};
  expect(late, 0, false, 23);
  expect(late, 1, true, 0);
  expect(late, 9, true, 8);
  expect(late, 10, false, 9);
  expect(late, 23, false, 22);

  // Before midnight, as when sleeping by day.
  Night day = {.start_hour = 8, .end_hour = 16};
  expect(day, 7, false, 23);
  expect(day, 8, true, 0);
  expect(day, 15, true, 7);
  expect(day, 16, false, 8);

  // Starting and ending at midnight.
  expect((Night){0, 8}, 0, true, 0);
  expect((Night){0, 8}, 23, false, 23);
  expect((Night){20, 0}, 23, true, 3);
  expect((Night){20, 0}, 0, false, 4);

  // No night.
  for (int hour = 0; hour < 24; hour++) {
    expect((Night){21, 21}, hour, false, (hour + 3) % 24);
  }

  if (s_failures) {
    printf("%d failure(s)\n", s_failures);
    return 1;
  }
  printf("all passed\n");
  return 0;
}

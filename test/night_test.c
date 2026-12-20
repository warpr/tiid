// Desktop tests for src/c/night.c. Run with bin/test.

#include <stdio.h>

#include "../src/c/night.h"

static int s_failures;

static void expect(int hour, bool expected) {
  bool actual = night_at_hour(hour);
  if (actual != expected) {
    printf("FAIL %02d:00\n  expected: %s\n  actual:   %s\n", hour, expected ? "night" : "day",
           actual ? "night" : "day");
    s_failures++;
  } else {
    printf("ok   %02d:00: %s\n", hour, actual ? "night" : "day");
  }
}

int main(void) {
  expect(0, true);
  expect(8, true);
  expect(9, false);
  expect(12, false);
  expect(20, false);
  expect(21, true);
  expect(23, true);

  if (s_failures) {
    printf("%d failure(s)\n", s_failures);
    return 1;
  }
  printf("all passed\n");
  return 0;
}

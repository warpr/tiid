// Desktop tests for src/c/zones.c. Run with bin/test.

#include <stdio.h>
#include <string.h>

#include "../src/c/zones.h"

static int s_failures;

static void check(const char *what, bool ok) {
  printf("%s %s\n", ok ? "ok  " : "FAIL", what);
  s_failures += !ok;
}

static void expect_rejected(const char *text) {
  Zone zones[ZONE_COUNT];
  memcpy(zones, zones_default, sizeof(zones));
  bool accepted = zones_parse(text, zones);
  printf("\"%s\": ", text);
  check("rejected, zones left alone",
        !accepted && memcmp(zones, zones_default, sizeof(zones)) == 0);
}

int main(void) {
  Zone zones[ZONE_COUNT];
  check("parses the defaults", zones_parse("PST-8 EST-5 UTC0 CET1 GST4 KST9", zones) &&
                                   memcmp(zones, zones_default, sizeof(zones)) == 0);
  check("parses the extremes", zones_parse("SST-11 AKDT-8 UTC0 CEST2 NZDT13 LINT14", zones) &&
                                   zones[0].offset_hours == -11 && zones[5].offset_hours == 14 &&
                                   strcmp(zones[3].label, "CEST") == 0);

  expect_rejected("");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST9 JST9");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST9 ");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST-");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST15");
  expect_rejected("PST-13 EST-5 UTC0 CET1 GST4 KST9");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 IST5.5");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 AZOST0");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 kst9");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 9");
  expect_rejected("PST-8 EST-5 UTC0 CET1 GST4 KST 9");

  const int64_t utc = 1797757200;  // 2026-12-20 09:00 UTC.
  check("hour in UTC", zone_hour(&(Zone){"UTC", 0}, utc) == 9);
  check("the end of the hour", zone_hour(&(Zone){"UTC", 0}, utc + 3599) == 9);
  check("hour to the west", zone_hour(&(Zone){"PST", -8}, utc) == 1);
  check("hour on the previous day", zone_hour(&(Zone){"SST", -11}, utc) == 22);
  check("hour on the next day", zone_hour(&(Zone){"LINT", 14}, utc + 2 * 3600) == 1);

  printf(s_failures ? "\n%d FAILED\n" : "\nall passed\n", s_failures);
  return s_failures ? 1 : 0;
}

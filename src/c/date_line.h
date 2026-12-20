#pragma once

// The date line of the top tile, e.g. "W51 SUN 20". Plain C with no Pebble
// dependencies, so it can be tested on a desktop machine.

// The Pebble SDK declares struct tm and strftime in pebble.h, not time.h.
#ifdef PBL_SDK_3
#include <pebble.h>
#else
#include <time.h>
#endif

// Longest case: "W52 WED 30".
#define DATE_LINE_SIZE sizeof("W00 WED 00")

// Write the ISO-8601 week, English day name and day of month of `tm` to `out`.
void date_line_format(const struct tm *tm, char out[DATE_LINE_SIZE]);

#include "date_line.h"

#include <stdio.h>

// A fixed table rather than %a, which may follow the watch's language.
static const char *const DAY_NAMES[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

void date_line_format(const struct tm *tm, char out[DATE_LINE_SIZE]) {
  char week[3];
  strftime(week, sizeof(week), "%V", tm);
  snprintf(out, DATE_LINE_SIZE, "W%s %s %d", week, DAY_NAMES[tm->tm_wday % 7], tm->tm_mday);
}

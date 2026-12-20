#include "night.h"

const Night night_default = {.start_hour = 21, .end_hour = 9};

bool night_at_hour(Night night, int hour) {
  int length = (night.end_hour - night.start_hour + 24) % 24;
  return night_hours_since_start(night, hour) < length;
}

int night_hours_since_start(Night night, int hour) {
  return (hour - night.start_hour + 24) % 24;
}

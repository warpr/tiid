#include "night.h"

bool night_at_hour(int hour) {
  return hour >= NIGHT_FROM_HOUR || hour < DAY_FROM_HOUR;
}

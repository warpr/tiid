#include "tile.h"

// Gothic Bold: capitals and digits start CAP_TOP rows below the top of the
// text box and are CAP_HEIGHT rows tall. Measured on the gabbro emulator.
#define VALUE_FONT FONT_KEY_GOTHIC_28_BOLD
#define VALUE_CAP_TOP 10
#define VALUE_CAP_HEIGHT 18
#define LABEL_FONT FONT_KEY_GOTHIC_14_BOLD
#define LABEL_CAP_TOP 5
#define LABEL_CAP_HEIGHT 9
#define LABEL_GAP 4  // Between the number and the label.

// Sleep is shown from SLEEP_FROM_HOUR until STEPS_FROM_HOUR, local time.
#define SLEEP_FROM_HOUR 21
#define STEPS_FROM_HOUR 9
// Sleep is counted from this hour on the evening the current night began.
#define SLEEP_WINDOW_START_HOUR 18

typedef struct {
  GPoint centre;  // Display centre, in the layer's own coordinates.
  uint16_t radius;
  const TileColors *colors;
  bool sleep;
  char value[16];
} TileData;

static TileData *prv_data(Layer *tile) {
  return layer_get_data(tile);
}

static void prv_draw_text(GContext *ctx, const char *text, const char *font_key, GRect bounds,
                          int16_t cap_y, int16_t cap_top) {
  GFont font = fonts_get_system_font(font_key);
  GRect box = GRect(0, cap_y - cap_top, bounds.size.w, cap_top * 3);
  graphics_draw_text(ctx, text, font, box, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);
}

static void prv_update(Layer *tile, GContext *ctx) {
  TileData *data = prv_data(tile);
  GRect bounds = layer_get_bounds(tile);

  // The layer's frame clips the circle to the part below the time.
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_fill_color(ctx, data->sleep ? data->colors->sleep_background
                                                   : data->colors->steps_background);
  graphics_fill_circle(ctx, data->centre, data->radius);

  // Centre the number and label, as a pair, in the tile's height.
  int16_t tile_height = data->centre.y + data->radius;
  int16_t block_height = VALUE_CAP_HEIGHT + LABEL_GAP + LABEL_CAP_HEIGHT;
  int16_t value_y = (tile_height - block_height) / 2;
  int16_t label_y = value_y + VALUE_CAP_HEIGHT + LABEL_GAP;

  graphics_context_set_text_color(ctx, data->colors->text);
  prv_draw_text(ctx, data->value, VALUE_FONT, bounds, value_y, VALUE_CAP_TOP);
  prv_draw_text(ctx, data->sleep ? "SLEEP" : "STEPS", LABEL_FONT, bounds, label_y, LABEL_CAP_TOP);
}

Layer *tile_create(GRect frame, GPoint display_centre, uint16_t radius, const TileColors *colors) {
  Layer *tile = layer_create_with_data(frame, sizeof(TileData));
  if (!tile) {
    return NULL;
  }
  *prv_data(tile) = (TileData){
    .centre = GPoint(display_centre.x - frame.origin.x, display_centre.y - frame.origin.y),
    .radius = radius,
    .colors = colors,
    .value = "--",
  };
  layer_set_update_proc(tile, prv_update);
  return tile;
}

void tile_destroy(Layer *tile) {
  layer_destroy(tile);
}

static bool prv_available(HealthMetric metric, time_t start, time_t end) {
  return health_service_metric_accessible(metric, start, end) &
         HealthServiceAccessibilityMaskAvailable;
}

void tile_refresh(Layer *tile, const struct tm *now) {
  TileData *data = prv_data(tile);
  time_t end = time(NULL);
  time_t today = time_start_of_today();

  data->sleep = now->tm_hour >= SLEEP_FROM_HOUR || now->tm_hour < STEPS_FROM_HOUR;
  strcpy(data->value, "--");

  if (data->sleep) {
    time_t start = today + SLEEP_WINDOW_START_HOUR * SECONDS_PER_HOUR;
    if (now->tm_hour < STEPS_FROM_HOUR) {
      start -= SECONDS_PER_DAY;  // After midnight: the night began yesterday evening.
    }
    if (prv_available(HealthMetricSleepSeconds, start, end)) {
      int minutes = health_service_sum(HealthMetricSleepSeconds, start, end) / 60;
      snprintf(data->value, sizeof(data->value), "%dh %dm", minutes / 60, minutes % 60);
    }
  } else if (prv_available(HealthMetricStepCount, today, end)) {
    snprintf(data->value, sizeof(data->value), "%d",
             (int)health_service_sum_today(HealthMetricStepCount));
  }

  layer_mark_dirty(tile);
}

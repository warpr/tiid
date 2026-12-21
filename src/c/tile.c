#include "tile.h"

// Digits and capitals start CAP_TOP rows below the top of the text box and are
// CAP_HEIGHT rows tall. Measured on the gabbro emulator.
// The number is in Roboto Bold, bundled in resources/fonts, to match the time.
#define VALUE_FONT_RESOURCE RESOURCE_ID_FONT_ROBOTO_BOLD_30
#define VALUE_CAP_TOP 8
#define VALUE_CAP_HEIGHT 22
#define LABEL_FONT FONT_KEY_GOTHIC_14_BOLD
#define LABEL_CAP_TOP 5
#define LABEL_CAP_HEIGHT 9
#define LABEL_GAP 8  // Between the number and the label.

// Sleep is counted from this many hours before the night started, to include falling
// asleep early.
#define SLEEP_HOURS_BEFORE_NIGHT 3

typedef struct {
  GPoint centre;  // Display centre, in the layer's own coordinates.
  uint16_t radius;
  const TileColors *colors;
  GFont value_font;
  GFont label_font;
  bool sleep;
  char value[16];
} TileData;

static TileData *prv_data(Layer *tile) {
  return layer_get_data(tile);
}

static void prv_draw_text(GContext *ctx, const char *text, GFont font, GRect bounds, int16_t cap_y,
                          int16_t cap_top) {
  GRect box = GRect(0, cap_y - cap_top, bounds.size.w, bounds.size.h);
  graphics_draw_text(ctx, text, font, box, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);
}

static void prv_update(Layer *tile, GContext *ctx) {
  TileData *data = prv_data(tile);
  GRect bounds = layer_get_bounds(tile);

  // The layer's frame clips the circle to the part below the time.
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_fill_color(ctx, data->colors->background);
  graphics_fill_circle(ctx, data->centre, data->radius);

  // Centre the number and label, as a pair, in the tile's height.
  int16_t tile_height = data->centre.y + data->radius;
  int16_t block_height = VALUE_CAP_HEIGHT + LABEL_GAP + LABEL_CAP_HEIGHT;
  int16_t value_y = (tile_height - block_height) / 2;
  int16_t label_y = value_y + VALUE_CAP_HEIGHT + LABEL_GAP;

  graphics_context_set_text_color(ctx, data->colors->text);
  prv_draw_text(ctx, data->value, data->value_font, bounds, value_y, VALUE_CAP_TOP);
  graphics_context_set_text_color(ctx, data->colors->label);
  prv_draw_text(ctx, data->sleep ? "SLEEP" : "STEPS", data->label_font, bounds, label_y,
                LABEL_CAP_TOP);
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
    .value_font = fonts_load_custom_font(resource_get_handle(VALUE_FONT_RESOURCE)),
    .label_font = fonts_get_system_font(LABEL_FONT),
    .value = "--",
  };
  layer_set_update_proc(tile, prv_update);
  return tile;
}

void tile_destroy(Layer *tile) {
  if (!tile) {
    return;
  }
  fonts_unload_custom_font(prv_data(tile)->value_font);
  layer_destroy(tile);
}

void tile_set_colors(Layer *tile, const TileColors *colors) {
  prv_data(tile)->colors = colors;
  layer_mark_dirty(tile);
}

static bool prv_available(HealthMetric metric, time_t start, time_t end) {
  return health_service_metric_accessible(metric, start, end) &
         HealthServiceAccessibilityMaskAvailable;
}

typedef struct {
  time_t start;
  time_t end;
  time_t seconds;
} SleepSum;

static bool prv_add_sleep(HealthActivity activity, time_t start, time_t end, void *context) {
  SleepSum *sum = context;
  // Sessions that overlap the window's edges only count the part inside it.
  time_t from = start > sum->start ? start : sum->start;
  time_t to = end < sum->end ? end : sum->end;
  if (to > from) {
    sum->seconds += to - from;
  }
  return true;
}

// health_service_sum() weights whole-day totals by the length of the range, so a
// range that starts yesterday evening adds part of yesterday's sleep. Summing the
// sleep sessions themselves matches the Pebble app.
static int prv_sleep_minutes(time_t start, time_t end) {
  SleepSum sum = {.start = start, .end = end};
  health_service_activities_iterate(HealthActivitySleep, start, end,
                                    HealthIterationDirectionFuture, prv_add_sleep, &sum);
  return sum.seconds / 60;
}

void tile_refresh(Layer *tile, const struct tm *now, Night night) {
  TileData *data = prv_data(tile);
  time_t end = time(NULL);
  time_t today = time_start_of_today();

  data->sleep = night_at_hour(night, now->tm_hour);
  strcpy(data->value, "--");

  if (data->sleep) {
    // Negative if the night started yesterday.
    int night_start_hour = now->tm_hour - night_hours_since_start(night, now->tm_hour);
    time_t start = today + (night_start_hour - SLEEP_HOURS_BEFORE_NIGHT) * SECONDS_PER_HOUR;
    if (prv_available(HealthMetricSleepSeconds, start, end)) {
      int minutes = prv_sleep_minutes(start, end);
      snprintf(data->value, sizeof(data->value), "%dh %dm", minutes / 60, minutes % 60);
    }
  } else if (prv_available(HealthMetricStepCount, today, end)) {
    snprintf(data->value, sizeof(data->value), "%d",
             (int)health_service_sum_today(HealthMetricStepCount));
  }

  layer_mark_dirty(tile);
}

#include <pebble.h>

// Pixels to push the seconds down so their baseline lines up with HH:MM.
// Pebble has no font-baseline API; tuned by eye on the gabbro emulator.
#define SECONDS_BASELINE_OFFSET 28

// Empty rows above the digits in Roboto Bold 49's text box, left out when centring
// vertically. Also tuned on the gabbro emulator.
#define HOURS_MINUTES_TOP_PADDING 14

typedef struct {
  GColor background;
  GColor foreground;
} Theme;

static const Theme s_dark_theme = {
  .background = {.argb = GColorBlackARGB8},
  .foreground = {.argb = GColorWhiteARGB8},
};

static const Theme *s_theme = &s_dark_theme;

static Window *s_window;
static Layer *s_time_layer;
static GFont s_hours_minutes_font;
static GFont s_seconds_font;

static char s_hours_minutes[sizeof("00:00")];
static char s_seconds[sizeof(".00")];
static bool s_show_seconds;

static GSize prv_text_size(const char *text, GFont font, GRect box) {
  return graphics_text_layout_get_content_size(text, font, box, GTextOverflowModeWordWrap,
                                               GTextAlignmentLeft);
}

static void prv_draw_text(GContext *ctx, const char *text, GFont font, GRect box) {
  graphics_draw_text(ctx, text, font, box, GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
}

static void prv_time_layer_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);

  GSize hm = prv_text_size(s_hours_minutes, s_hours_minutes_font, bounds);
  // Always reserve room for the seconds, so HH:MM doesn't move when they appear.
  GSize sec = prv_text_size(".00", s_seconds_font, bounds);

  int16_t x = (bounds.size.w - (hm.w + sec.w)) / 2;
  int16_t y = (bounds.size.h - (hm.h - HOURS_MINUTES_TOP_PADDING)) / 2 - HOURS_MINUTES_TOP_PADDING;

  graphics_context_set_text_color(ctx, s_theme->foreground);
  prv_draw_text(ctx, s_hours_minutes, s_hours_minutes_font,
                GRect(x, y, bounds.size.w - x, bounds.size.h - y));

  if (s_show_seconds) {
    int16_t sec_x = x + hm.w;
    int16_t sec_y = y + SECONDS_BASELINE_OFFSET;
    prv_draw_text(ctx, s_seconds, s_seconds_font,
                  GRect(sec_x, sec_y, bounds.size.w - sec_x, bounds.size.h - sec_y));
  }
}

static void prv_update_time(struct tm *now) {
  strftime(s_hours_minutes, sizeof(s_hours_minutes), "%H:%M", now);
  strftime(s_seconds, sizeof(s_seconds), ".%S", now);
  layer_mark_dirty(s_time_layer);
}

static void prv_update_time_now(void) {
  time_t t = time(NULL);
  prv_update_time(localtime(&t));
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  prv_update_time(tick_time);
}

// Tick every second only while the seconds are visible; once a minute otherwise.
static void prv_set_show_seconds(bool show) {
  s_show_seconds = show;
  tick_timer_service_subscribe(show ? SECOND_UNIT : MINUTE_UNIT, prv_tick_handler);
  prv_update_time_now();
}

static void prv_backlight_handler(bool on) {
  prv_set_show_seconds(on);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);

  s_hours_minutes_font = fonts_get_system_font(FONT_KEY_ROBOTO_BOLD_SUBSET_49);
  s_seconds_font = fonts_get_system_font(FONT_KEY_ROBOTO_CONDENSED_21);

  s_time_layer = layer_create(layer_get_bounds(window_layer));
  layer_set_update_proc(s_time_layer, prv_time_layer_update);
  layer_add_child(window_layer, s_time_layer);
}

static void prv_window_unload(Window *window) {
  layer_destroy(s_time_layer);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_background_color(s_window, s_theme->background);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, false);

  backlight_service_subscribe(prv_backlight_handler);
  prv_set_show_seconds(light_is_on());
}

static void prv_deinit(void) {
  backlight_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}

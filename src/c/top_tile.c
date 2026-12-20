#include "top_tile.h"

#include "date_line.h"

// Digits and capitals start CAP_TOP rows below the top of the text box and are
// CAP_HEIGHT rows tall. Measured on the gabbro emulator.
#define BATTERY_FONT FONT_KEY_GOTHIC_28_BOLD
#define BATTERY_CAP_TOP 10
#define BATTERY_CAP_HEIGHT 18
#define DATE_FONT FONT_KEY_GOTHIC_24_BOLD
#define DATE_CAP_TOP 8
#define DATE_CAP_HEIGHT 14
#define LINE_GAP 8       // Between the battery line and the date line.
#define BOTTOM_MARGIN 6  // Between the date line and the tile's flat bottom.

// The battery icon: a body with a terminal nub on its right.
#define BODY_WIDTH 28
#define BODY_HEIGHT 16
#define OUTLINE 2
#define NUB_WIDTH 3
#define NUB_HEIGHT 8
#define ICON_WIDTH (BODY_WIDTH + NUB_WIDTH)
#define ICON_GAP 5  // Between the icon and the percentage.
#define LOW_BATTERY_PERCENT 15

// A lightning bolt, in the body's coordinates.
static const GPoint BOLT_POINTS[] = {
  {15, 2}, {20, 2}, {17, 6}, {20, 6}, {11, 13}, {14, 8}, {11, 8},
};

typedef struct {
  GPoint centre;  // Display centre, in the layer's own coordinates.
  uint16_t radius;
  const TopTileColors *colors;
  GFont battery_font;
  GFont date_font;
  GPath *bolt;
  BatteryChargeState battery;
  char percent[sizeof("100%")];
  char date[DATE_LINE_SIZE];
} TopTileData;

static TopTileData *prv_data(Layer *tile) {
  return layer_get_data(tile);
}

static GSize prv_text_size(const char *text, GFont font, GRect bounds) {
  return graphics_text_layout_get_content_size(text, font, bounds, GTextOverflowModeWordWrap,
                                               GTextAlignmentLeft);
}

static void prv_draw_battery_icon(GContext *ctx, TopTileData *data, GPoint origin) {
  const TopTileColors *colors = data->colors;
  GRect body = GRect(origin.x, origin.y, BODY_WIDTH, BODY_HEIGHT);

  graphics_context_set_fill_color(ctx, colors->text);
  graphics_fill_rect(ctx, body, 0, GCornerNone);
  graphics_fill_rect(ctx,
                     GRect(origin.x + BODY_WIDTH, origin.y + (BODY_HEIGHT - NUB_HEIGHT) / 2,
                           NUB_WIDTH, NUB_HEIGHT),
                     0, GCornerNone);

  // Clear the inside, then fill it in proportion to the charge.
  GRect inside = grect_inset(body, GEdgeInsets(OUTLINE));
  graphics_context_set_fill_color(ctx, colors->background);
  graphics_fill_rect(ctx, inside, 0, GCornerNone);

  uint8_t percent = data->battery.charge_percent;
  GRect fill = inside;
  fill.size.w = inside.size.w * percent / 100;
  graphics_context_set_fill_color(
      ctx, percent <= LOW_BATTERY_PERCENT ? colors->low_battery : colors->text);
  graphics_fill_rect(ctx, fill, 0, GCornerNone);

  if (data->battery.is_charging || data->battery.is_plugged) {
    gpath_move_to(data->bolt, origin);
    graphics_context_set_fill_color(ctx, colors->background);
    graphics_context_set_stroke_color(ctx, colors->text);
    graphics_context_set_stroke_width(ctx, 1);
    gpath_draw_filled(ctx, data->bolt);
    gpath_draw_outline(ctx, data->bolt);
  }
}

static void prv_update(Layer *tile, GContext *ctx) {
  TopTileData *data = prv_data(tile);
  GRect bounds = layer_get_bounds(tile);

  // The layer's frame clips the circle to the part above the time.
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_fill_color(ctx, data->colors->background);
  graphics_fill_circle(ctx, data->centre, data->radius);
  graphics_context_set_antialiased(ctx, false);

  // The two lines sit just above the tile's flat bottom, where it is widest.
  int16_t date_y = bounds.size.h - BOTTOM_MARGIN - DATE_CAP_HEIGHT;
  int16_t battery_y = date_y - LINE_GAP - BATTERY_CAP_HEIGHT;

  // Battery line: icon, gap, percentage, centred as a whole.
  GSize percent = prv_text_size(data->percent, data->battery_font, bounds);
  int16_t x = data->centre.x - (ICON_WIDTH + ICON_GAP + percent.w) / 2;
  prv_draw_battery_icon(
      ctx, data, GPoint(x, battery_y + (BATTERY_CAP_HEIGHT - BODY_HEIGHT) / 2));

  graphics_context_set_text_color(ctx, data->colors->text);
  int16_t text_x = x + ICON_WIDTH + ICON_GAP;
  graphics_draw_text(ctx, data->percent, data->battery_font,
                     GRect(text_x, battery_y - BATTERY_CAP_TOP, bounds.size.w - text_x,
                           bounds.size.h),
                     GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);

  graphics_draw_text(ctx, data->date, data->date_font,
                     GRect(0, date_y - DATE_CAP_TOP, bounds.size.w, bounds.size.h),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

Layer *top_tile_create(GRect frame, GPoint display_centre, uint16_t radius,
                       const TopTileColors *colors) {
  Layer *tile = layer_create_with_data(frame, sizeof(TopTileData));
  if (!tile) {
    return NULL;
  }
  *prv_data(tile) = (TopTileData){
    .centre = GPoint(display_centre.x - frame.origin.x, display_centre.y - frame.origin.y),
    .radius = radius,
    .colors = colors,
    .battery_font = fonts_get_system_font(BATTERY_FONT),
    .date_font = fonts_get_system_font(DATE_FONT),
    .bolt = gpath_create(&(GPathInfo){
      .num_points = ARRAY_LENGTH(BOLT_POINTS),
      .points = (GPoint *)BOLT_POINTS,
    }),
  };
  layer_set_update_proc(tile, prv_update);
  return tile;
}

void top_tile_destroy(Layer *tile) {
  if (!tile) {
    return;
  }
  gpath_destroy(prv_data(tile)->bolt);
  layer_destroy(tile);
}

void top_tile_set_battery(Layer *tile, BatteryChargeState battery) {
  TopTileData *data = prv_data(tile);
  data->battery = battery;
  snprintf(data->percent, sizeof(data->percent), "%d%%", battery.charge_percent);
  layer_mark_dirty(tile);
}

void top_tile_set_date(Layer *tile, const struct tm *now) {
  date_line_format(now, prv_data(tile)->date);
  layer_mark_dirty(tile);
}

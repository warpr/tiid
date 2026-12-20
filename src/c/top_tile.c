#include "top_tile.h"

#include "date_line.h"

// Digits and capitals start CAP_TOP rows below the top of the text box and are
// CAP_HEIGHT rows tall. Measured on the gabbro emulator.
#define BATTERY_FONT FONT_KEY_GOTHIC_24_BOLD
#define BATTERY_CAP_TOP 10
#define BATTERY_CAP_HEIGHT 14
#define DATE_FONT FONT_KEY_GOTHIC_28_BOLD
#define DATE_CAP_TOP 10
#define DATE_CAP_HEIGHT 18
#define LINE_GAP 8  // Between the battery line and the date line.

// The battery icons, from resources/images/battery.png: a row of ICON_COUNT
// icons, each ICON_WIDTH x ICON_HEIGHT, ICON_PITCH apart, starting at ICON_ORIGIN.
// Drawn in two colours: the lighter one becomes transparent, the darker one the
// tile's text colour.
#define ICON_RESOURCE RESOURCE_ID_IMAGE_BATTERY
#define ICON_ORIGIN GPoint(1, 1)
#define ICON_WIDTH 8
#define ICON_HEIGHT 14
#define ICON_PITCH 10
#define ICON_GAP 5  // Between the icon and the percentage.

// Shown when the charge is above FULL_ABOVE_PERCENT, at or below
// EMPTY_AT_OR_BELOW_PERCENT, half-full in between, and the plug when charging.
#define FULL_ABOVE_PERCENT 60
#define EMPTY_AT_OR_BELOW_PERCENT 20

// Below this charge, unless charging, the tile switches to its low-battery colours.
#define LOW_BATTERY_PERCENT 15

typedef enum {
  IconFull,
  IconHalf,
  IconEmpty,
  IconCharging,
  ICON_COUNT,
} Icon;

typedef struct {
  GPoint centre;  // Display centre, in the layer's own coordinates.
  uint16_t radius;
  const TopTileColors *colors;
  GFont battery_font;
  GFont date_font;
  GBitmap *icon_sheet;
  GBitmap *icons[ICON_COUNT];  // Parts of icon_sheet, sharing its palette.
  GColor *icon_ink;            // The icons' colour, in that palette.
  Icon icon;
  bool low_battery;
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

// Make the sheet's lighter colour transparent. Returns the palette entry of the
// darker one, the ink, or NULL if there is no palette.
static GColor *prv_prepare_palette(GBitmap *sheet) {
  GColor *palette = gbitmap_get_palette(sheet);
  if (!palette) {
    return NULL;
  }
  GColor *ink = NULL;
  for (int i = 0; i < 2; i++) {
    GColor c = palette[i];
    if (c.r + c.g + c.b >= 6) {  // Each channel is 0-3.
      palette[i] = GColorClear;
    } else {
      ink = &palette[i];
    }
  }
  return ink;
}

static void prv_update(Layer *tile, GContext *ctx) {
  TopTileData *data = prv_data(tile);
  GRect bounds = layer_get_bounds(tile);
  GColor background = data->low_battery ? data->colors->low_background : data->colors->background;
  GColor text = data->low_battery ? data->colors->low_text : data->colors->text;

  // The layer's frame clips the circle to the part above the time.
  graphics_context_set_antialiased(ctx, true);
  graphics_context_set_fill_color(ctx, background);
  graphics_fill_circle(ctx, data->centre, data->radius);
  graphics_context_set_antialiased(ctx, false);

  // Centre the two lines, as a pair, between the top of the curve and the
  // tile's flat bottom.
  int16_t tile_top = data->centre.y - data->radius;
  int16_t block_height = BATTERY_CAP_HEIGHT + LINE_GAP + DATE_CAP_HEIGHT;
  int16_t battery_y = tile_top + (bounds.size.h - tile_top - block_height) / 2;
  int16_t date_y = battery_y + BATTERY_CAP_HEIGHT + LINE_GAP;

  // Battery line: icon, gap, percentage, centred as a whole.
  GSize percent = prv_text_size(data->percent, data->battery_font, bounds);
  int16_t x = data->centre.x - (ICON_WIDTH + ICON_GAP + percent.w) / 2;
  GBitmap *icon = data->icons[data->icon];
  if (icon) {
    if (data->icon_ink) {
      *data->icon_ink = text;
    }
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    graphics_draw_bitmap_in_rect(
        ctx, icon,
        GRect(x, battery_y + (BATTERY_CAP_HEIGHT - ICON_HEIGHT) / 2, ICON_WIDTH, ICON_HEIGHT));
  }

  graphics_context_set_text_color(ctx, text);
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
    .icon_sheet = gbitmap_create_with_resource(ICON_RESOURCE),
    .icon = IconEmpty,
  };
  TopTileData *data = prv_data(tile);
  if (data->icon_sheet) {
    data->icon_ink = prv_prepare_palette(data->icon_sheet);
    for (int i = 0; i < ICON_COUNT; i++) {
      GRect rect = GRect(ICON_ORIGIN.x + i * ICON_PITCH, ICON_ORIGIN.y, ICON_WIDTH, ICON_HEIGHT);
      data->icons[i] = gbitmap_create_as_sub_bitmap(data->icon_sheet, rect);
    }
  }
  layer_set_update_proc(tile, prv_update);
  return tile;
}

void top_tile_destroy(Layer *tile) {
  if (!tile) {
    return;
  }
  TopTileData *data = prv_data(tile);
  for (int i = 0; i < ICON_COUNT; i++) {
    gbitmap_destroy(data->icons[i]);
  }
  gbitmap_destroy(data->icon_sheet);
  layer_destroy(tile);
}

void top_tile_set_colors(Layer *tile, const TopTileColors *colors) {
  prv_data(tile)->colors = colors;
  layer_mark_dirty(tile);
}

void top_tile_set_battery(Layer *tile, BatteryChargeState battery) {
  TopTileData *data = prv_data(tile);
  uint8_t percent = battery.charge_percent;
  bool charging = battery.is_charging || battery.is_plugged;
  data->low_battery = percent < LOW_BATTERY_PERCENT && !charging;
  if (charging) {
    data->icon = IconCharging;
  } else if (percent > FULL_ABOVE_PERCENT) {
    data->icon = IconFull;
  } else if (percent > EMPTY_AT_OR_BELOW_PERCENT) {
    data->icon = IconHalf;
  } else {
    data->icon = IconEmpty;
  }
  snprintf(data->percent, sizeof(data->percent), "%d%%", percent);
  layer_mark_dirty(tile);
}

void top_tile_set_date(Layer *tile, const struct tm *now) {
  date_line_format(now, prv_data(tile)->date);
  layer_mark_dirty(tile);
}

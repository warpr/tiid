#pragma once

// The tile above the time: battery level on the upper line, the date below it.

#include <pebble.h>

typedef struct {
  GColor background;
  GColor text;  // The battery icon too.
  // Instead of the above when the battery is low and not charging.
  GColor low_background;
  GColor low_text;
} TopTileColors;

// Create the tile as a layer covering `frame`: the area above the time. Its
// shape is the part of a circle of `radius` around the display centre that
// falls inside `frame`.
Layer *top_tile_create(GRect frame, GPoint display_centre, uint16_t radius,
                       const TopTileColors *colors);

void top_tile_destroy(Layer *tile);

// Switch to `colors`, which must outlive the tile.
void top_tile_set_colors(Layer *tile, const TopTileColors *colors);

void top_tile_set_battery(Layer *tile, BatteryChargeState battery);

// Show the date of the local time `now`.
void top_tile_set_date(Layer *tile, const struct tm *now);

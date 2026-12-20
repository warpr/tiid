#pragma once

// The health tile below the time: sleep duration at night, steps by day.

#include <pebble.h>

#include "night.h"

typedef struct {
  GColor background;
  GColor text;   // The number.
  GColor label;  // "SLEEP" or "STEPS" below it.
} TileColors;

// Create the tile as a layer covering `frame`: the area below the time. Its
// shape is the part of a circle of `radius` around the display centre that
// falls inside `frame`.
Layer *tile_create(GRect frame, GPoint display_centre, uint16_t radius, const TileColors *colors);

void tile_destroy(Layer *tile);

// Switch to `colors`, which must outlive the tile.
void tile_set_colors(Layer *tile, const TileColors *colors);

// Re-read the health data and pick sleep or steps for the local time `now`.
void tile_refresh(Layer *tile, const struct tm *now, Night night);

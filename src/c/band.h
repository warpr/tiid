#pragma once

// The outer band: six timezones as text curved around the edge of the round
// display, rendered once into a full-screen bitmap and reused until it changes.

#include <pebble.h>

#include "zones.h"

// Where the band starts, in pixels from the centre of the display.
#define BAND_INNER_RADIUS 94

// A full-screen bitmap to render the band into, or NULL if out of memory.
GBitmap *band_create(GSize size);

// Render the band for `zones` at `now` into `band`: `text_color` on a `band_color`
// ring, with `face_color` inside it. This uses the frame buffer as a scratch
// canvas, so call it from a layer's update proc *before* drawing anything that
// should be visible, and draw `band` afterwards.
void band_render(GBitmap *band, GContext *ctx, GColor face_color, GColor band_color,
                 GColor text_color, const Zone zones[ZONE_COUNT], time_t now);

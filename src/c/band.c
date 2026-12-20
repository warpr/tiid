#include "band.h"

// Band geometry, in pixels from the centre of the display. The band runs from
// BAND_INNER_RADIUS (band.h) out to the edge of the display.
#define BAND_PADDING 9

// Gothic 28 Bold: capitals and digits are CAP_HEIGHT rows tall, starting
// CAP_TOP rows below the top of the text box. Measured on the gabbro emulator.
#define BAND_FONT FONT_KEY_GOTHIC_28_BOLD
#define CAP_TOP 10
#define CAP_HEIGHT 18

// Widest chunk we can hold. The widest label in src/pkjs/places.js, "00 AWST", is 83 px.
#define STRIP_WIDTH 88

#define HALF_TURN (TRIG_MAX_ANGLE / 2)
#define SLOTS_PER_HALF 3

// Fixed point: 1/256 of a pixel.
#define FP_SHIFT 8
#define FP_ONE (1 << FP_SHIFT)

// Text coverage of each chunk, 0 (none) to 255 (full), CAP_HEIGHT rows tall.
static uint8_t s_strips[ZONE_COUNT][CAP_HEIGHT][STRIP_WIDTH];
static int16_t s_strip_widths[ZONE_COUNT];

GBitmap *band_create(GSize size) {
  return gbitmap_create_blank(size, GBitmapFormat8Bit);
}

// Where chunk i is drawn on the scratch canvas: two columns, three rows, all
// well inside the round display's visible area.
static GPoint prv_scratch_origin(int i) {
  return GPoint(30 + (i % 2) * 110, 70 + (i / 2) * 30);
}

// Draw each "HH ABBR" chunk flat into the frame buffer, then copy the pixels out.
static bool prv_capture_strips(GContext *ctx, GSize size, const Zone zones[ZONE_COUNT],
                               time_t now) {
  GFont font = fonts_get_system_font(BAND_FONT);

  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, GRect(0, 0, size.w, size.h), 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);

  for (int i = 0; i < ZONE_COUNT; i++) {
    char text[sizeof("00 CEST")];
    snprintf(text, sizeof(text), "%02d %s", zone_hour(&zones[i], now), zones[i].label);

    GPoint origin = prv_scratch_origin(i);
    GRect box = GRect(origin.x, origin.y - CAP_TOP, STRIP_WIDTH, CAP_TOP + CAP_HEIGHT + 10);
    GSize text_size = graphics_text_layout_get_content_size(
        text, font, box, GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft);
    s_strip_widths[i] = text_size.w < STRIP_WIDTH ? text_size.w : STRIP_WIDTH;
    graphics_draw_text(ctx, text, font, box, GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentLeft, NULL);
  }

  GBitmap *frame = graphics_capture_frame_buffer(ctx);
  if (!frame) {
    return false;
  }
  for (int i = 0; i < ZONE_COUNT; i++) {
    GPoint origin = prv_scratch_origin(i);
    for (int row = 0; row < CAP_HEIGHT; row++) {
      GBitmapDataRowInfo info = gbitmap_get_data_row_info(frame, origin.y + row);
      for (int col = 0; col < s_strip_widths[i]; col++) {
        int x = origin.x + col;
        bool lit = x >= info.min_x && x <= info.max_x && (info.data[x] & 0x3F);
        s_strips[i][row][col] = lit ? 255 : 0;
      }
    }
  }
  graphics_release_frame_buffer(ctx, frame);
  return true;
}

static uint32_t prv_isqrt(uint32_t n) {
  uint32_t root = 0;
  uint32_t bit = 1u << 30;
  while (bit > n) {
    bit >>= 2;
  }
  while (bit) {
    if (n >= root + bit) {
      n -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
    bit >>= 2;
  }
  return root;
}

static int32_t prv_floor_fp(int32_t v) {
  return v >= 0 ? v >> FP_SHIFT : -((-v + FP_ONE - 1) >> FP_SHIFT);
}

static int prv_strip_at(int zone, int32_t col, int32_t row) {
  if (col < 0 || col >= s_strip_widths[zone] || row < 0 || row >= CAP_HEIGHT) {
    return 0;
  }
  return s_strips[zone][row][col];
}

// Bilinear sample of a strip at (u, v), in fixed point, where (0, 0) is the
// centre of the strip's first pixel. Returns coverage 0-255.
static int prv_sample(int zone, int32_t u, int32_t v) {
  int32_t col = prv_floor_fp(u);
  int32_t row = prv_floor_fp(v);
  if (col < -1 || col >= STRIP_WIDTH || row < -1 || row >= CAP_HEIGHT) {
    return 0;
  }
  int32_t fx = u - col * FP_ONE;
  int32_t fy = v - row * FP_ONE;

  int32_t top = prv_strip_at(zone, col, row) * (FP_ONE - fx) +
                prv_strip_at(zone, col + 1, row) * fx;
  int32_t bottom = prv_strip_at(zone, col, row + 1) * (FP_ONE - fx) +
                   prv_strip_at(zone, col + 1, row + 1) * fx;
  return (top * (FP_ONE - fy) + bottom * fy) >> (2 * FP_SHIFT);
}

// Mix two colours channel by channel; t runs from 0 (all a) to 255 (all b).
static uint8_t prv_mix(GColor a, GColor b, int t) {
  int r = (a.r * (255 - t) + b.r * t + 127) / 255;
  int g = (a.g * (255 - t) + b.g * t + 127) / 255;
  int bl = (a.b * (255 - t) + b.b * t + 127) / 255;
  return (3 << 6) | (r << 4) | (g << 2) | bl;  // Fully opaque.
}

void band_render(GBitmap *band, GContext *ctx, GColor face_color, GColor band_color,
                 GColor text_color, const Zone zones[ZONE_COUNT], time_t now) {
  GSize size = gbitmap_get_bounds(band).size;
  if (!prv_capture_strips(ctx, size, zones, now)) {
    return;
  }

  const int32_t outer = size.w / 2;
  const int32_t text_outer = (outer - BAND_PADDING) * FP_ONE;
  const int32_t text_inner = (BAND_INNER_RADIUS + BAND_PADDING) * FP_ONE;
  // Letters are true to size at the middle of the band.
  const int32_t mid_radius = (BAND_INNER_RADIUS + outer) / 2;
  // Pixels outside this ring are either inside the band or off the round display.
  const uint32_t r2_min = (uint32_t)((BAND_INNER_RADIUS - 1) * FP_ONE) *
                          (uint32_t)((BAND_INNER_RADIUS - 1) * FP_ONE);
  const uint32_t r2_max = (uint32_t)((outer + 1) * FP_ONE) * (uint32_t)((outer + 1) * FP_ONE);
  const uint8_t face = face_color.argb;

  for (int y = 0; y < size.h; y++) {
    GBitmapDataRowInfo info = gbitmap_get_data_row_info(band, y);
    // Pixel centres relative to the display centre.
    int32_t dy = (2 * y + 1 - size.h) * (FP_ONE / 2);

    for (int x = 0; x < size.w; x++) {
      int32_t dx = (2 * x + 1 - size.w) * (FP_ONE / 2);
      uint32_t r2 = (uint32_t)(dx * dx) + (uint32_t)(dy * dy);
      if (r2 < r2_min || r2 > r2_max) {
        info.data[x] = face;
        continue;
      }
      int32_t r = prv_isqrt(r2);

      // Anti-aliased inner edge: 0 inside the band's inner radius, 255 a pixel out.
      int32_t edge = r - BAND_INNER_RADIUS * FP_ONE;
      edge = edge < 0 ? 0 : edge >= FP_ONE ? 255 : edge;

      // 0 points right; screen y grows downwards, so angles run clockwise.
      int32_t angle = atan2_lookup(dy >> 4, dx >> 4);
      bool top = angle >= HALF_TURN;
      // Both halves read left to right: 0 at 9 o'clock, HALF_TURN at 3 o'clock.
      int32_t phi = top ? angle - HALF_TURN : HALF_TURN - angle;

      int slot = phi * SLOTS_PER_HALF / HALF_TURN;
      slot = slot >= SLOTS_PER_HALF ? SLOTS_PER_HALF - 1 : slot;
      int32_t slot_centre = (2 * slot + 1) * HALF_TURN / (2 * SLOTS_PER_HALF);
      int zone = (top ? 0 : SLOTS_PER_HALF) + slot;

      // Arc length from the slot centre at mid_radius: dphi * 2pi * r, with
      // 2pi in 1/256 units being 1608.
      int32_t along = (phi - slot_centre) * mid_radius * 1608 / TRIG_MAX_ANGLE;
      int32_t u = s_strip_widths[zone] * FP_ONE / 2 + along - FP_ONE / 2;
      // Top half: letters' tops face out. Bottom half: they face the centre.
      int32_t v = (top ? text_outer - r : r - text_inner) - FP_ONE / 2;

      int coverage = prv_sample(zone, u, v);
      GColor inside = (GColor){.argb = prv_mix(band_color, text_color, coverage)};
      info.data[x] = prv_mix(face_color, inside, edge);
    }
  }
}

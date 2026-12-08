// Flames that rise toward whichever end is up.
#include "effect.h"

static uint8_t heat[ALONG][AROUND];  // row 0 is the low end
static Rng rng;
static uint32_t owed;  // milliseconds not yet turned into steps

static void reset(uint32_t seed) {
  rng.seed(seed);
  owed = 0;
  for (auto& row : heat)
    for (auto& h : row) h = 0;
}

static void step() {
  for (uint8_t a = 0; a < AROUND; a++) {
    for (uint8_t y = 0; y < ALONG; y++) {
      const uint8_t cool = (uint8_t)rng.below(20);
      heat[y][a] = heat[y][a] > cool ? heat[y][a] - cool : 0;
    }
    for (int y = ALONG - 1; y >= 2; y--) heat[y][a] = (uint8_t)((heat[y - 1][a] + 2 * heat[y - 2][a]) / 3);
    if (rng.below(256) < 120) {
      const uint8_t y = (uint8_t)rng.below(3);
      const uint16_t h = heat[y][a] + 160 + rng.below(96);
      heat[y][a] = h > 255 ? 255 : (uint8_t)h;
    }
  }
}

// black -> red -> orange -> yellow -> near white
static Rgb heatColour(uint8_t h) {
  const uint8_t t = (uint8_t)((uint16_t)h * 191 / 255);
  const uint8_t ramp = (uint8_t)((t & 63) << 2);
  if (t & 0x80) return {255, 255, ramp};
  if (t & 0x40) return {255, ramp, 0};
  return {ramp, 0, 0};
}

static void render(const EffectInput& in, Frame& out, Star&) {
  owed += in.dtMs;
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) step();
  if (owed >= STEP_MS) owed = 0;
  const bool flip = in.motion.up < 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t a = 0; a < AROUND; a++) out.at(a, flip ? ALONG - 1 - y : y) = heatColour(heat[y][a]);
}

const Effect FIRE = {"fire", "fire", reset, render};

// White flakes that drift toward whichever end is low. Held level they hang
// almost still. The star twinkles white.
#include <cmath>

#include "effect.h"

struct Flake {
  float around, along;
  float speed;   // LEDs a second when the wand is upright
  float bright;  // 0 .. 1
  float sway, swayRate;
};
static const int COUNT = 14;

static Flake flakes[COUNT];
static Rng rng;
static uint32_t owed;

static void renew(Flake& f, float along) {
  f.around = rng.unit() * AROUND;
  f.along = along;
  f.speed = 4.0f + 5.0f * rng.unit();
  f.bright = 0.45f + 0.55f * rng.unit();
  f.sway = rng.unit() * 6.28f;
  f.swayRate = 0.8f + 1.2f * rng.unit();
}

static void reset(uint32_t seed) {
  rng.seed(seed);
  owed = 0;
  for (Flake& f : flakes) renew(f, rng.unit() * ALONG);
}

static void step(float up) {
  const float dt = STEP_MS / 1000.0f;
  const float u = up > 1 ? 1 : up < -1 ? -1 : up;
  for (Flake& f : flakes) {
    f.along -= f.speed * u * dt;
    f.sway += f.swayRate * dt;
    f.around += 0.7f * sinf(f.sway) * dt;
    // Gone past one end: a new flake comes in at the other.
    if (f.along < -1.0f) renew(f, ALONG + rng.unit());
    else if (f.along > ALONG + 1.0f) renew(f, -rng.unit());
  }
}

static void render(const EffectInput& in, Frame& out, Star& star) {
  owed += in.dtMs;
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) step(in.motion.up);
  if (owed >= STEP_MS) owed = 0;
  out.fill({0, 0, 0});
  for (const Flake& f : flakes) {
    const uint8_t v = (uint8_t)(255.0f * f.bright);
    addPoint(out, f.around, f.along, {v, v, v});
  }
  // Each LED of the star at its own pace, on its white LED only.
  for (uint8_t i = 0; i < STAR_LEDS; i++) {
    const uint32_t period = 1100 + 230 * i;
    const float wave = 0.5f + 0.5f * sinf((float)(in.timeMs % period) * (6.2831853f / (float)period) + i);
    star.led[i] = {0, 0, 0, (uint8_t)(25.0f + 110.0f * wave * wave)};
  }
}

const Effect SNOW = {"snow", "snow", reset, render};

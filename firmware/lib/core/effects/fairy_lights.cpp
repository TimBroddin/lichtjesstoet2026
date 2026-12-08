// Small bulbs at fixed places, in five colours. Each breathes at its own pace
// between faint and full, and now and then one changes colour. The star glows
// warm white.
#include <cmath>
#include <cstdlib>

#include "effect.h"

struct Bulb {
  uint8_t around, along;
  uint8_t colour;
  float phase;   // 0 .. 1; 0 is the faintest moment
  float period;  // seconds
};
static const int MAX = 20;
static const float FAINT = 0.12f;
// red, green, gold, blue, pink
static const Rgb COLOURS[5] = {{255, 0, 0}, {0, 255, 0}, {255, 150, 0}, {0, 60, 255}, {255, 40, 120}};

static Bulb bulbs[MAX];
static int count;
static Rng rng;
static float starPhase;

static bool tooClose(uint8_t around, uint8_t along) {
  for (int i = 0; i < count; i++) {
    int da = abs((int)bulbs[i].around - (int)around);
    if (da > AROUND / 2) da = AROUND - da;
    if (da <= 1 && abs((int)bulbs[i].along - (int)along) <= 1) return true;
  }
  return false;
}

static void reset(uint32_t seed) {
  rng.seed(seed);
  count = 0;
  starPhase = 0;
  for (int tries = 0; tries < 400 && count < MAX; tries++) {
    const uint8_t around = (uint8_t)rng.below(AROUND), along = (uint8_t)rng.below(ALONG);
    if (tooClose(around, along)) continue;
    bulbs[count++] = {around, along, (uint8_t)rng.below(5), rng.unit(), 2.0f + 3.0f * rng.unit()};
  }
}

static void render(const EffectInput& in, Frame& out, Star& star) {
  const float dt = (float)(in.dtMs > 100 ? 100 : in.dtMs) / 1000.0f;
  out.fill({0, 0, 0});
  for (int i = 0; i < count; i++) {
    Bulb& b = bulbs[i];
    b.phase += dt / b.period;
    if (b.phase >= 1.0f) {
      b.phase -= 1.0f;
      // At its faintest a bulb sometimes comes back in another colour.
      if (rng.below(3) == 0) b.colour = (uint8_t)((b.colour + 1 + rng.below(4)) % 5);
    }
    const float level = FAINT + (1.0f - FAINT) * (0.5f - 0.5f * cosf(6.2831853f * b.phase));
    out.at(b.around, b.along) = dim(COLOURS[b.colour], (uint8_t)(255.0f * level));
  }
  starPhase += dt / 7.0f;
  if (starPhase >= 1.0f) starPhase -= 1.0f;
  const float glow = 0.8f + 0.2f * sinf(6.2831853f * starPhase);
  star.fill({(uint8_t)(50 * glow), (uint8_t)(20 * glow), 0, (uint8_t)(190 * glow)});
}

const Effect FAIRY_LIGHTS = {"fairy lights", "fairy", reset, render};

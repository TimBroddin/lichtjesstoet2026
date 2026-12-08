// Slow bands of green, teal and violet that flow along the tube with dark
// between them. On the clock, so wands that are together show the same sky.
// Twisting the wand turns the bands round the tube.
#include <cmath>

#include "effect.h"

static const float TWO_PI = 6.2831853f;
static const Rgb GREEN = {0, 255, 60}, TEAL = {0, 200, 180}, VIOLET = {150, 40, 255};

static float turned;  // how far twisting has turned the picture, in turns

static void reset(uint32_t) { turned = 0; }

// The clock as an angle that comes round every `periodMs`. The four periods
// share no factor, so the picture does not repeat for days.
static float angle(uint32_t timeMs, uint32_t periodMs) { return (float)(timeMs % periodMs) * (TWO_PI / (float)periodMs); }

static Rgb blend(Rgb a, Rgb b, float k) {
  return {(uint8_t)(a.r + (b.r - a.r) * k), (uint8_t)(a.g + (b.g - a.g) * k), (uint8_t)(a.b + (b.b - a.b) * k)};
}
// 0 is green, 0.5 teal, 1 violet.
static Rgb sky(float q) { return q < 0.5f ? blend(GREEN, TEAL, q * 2.0f) : blend(TEAL, VIOLET, q * 2.0f - 1.0f); }

static void render(const EffectInput& in, Frame& out, Star& star) {
  turned += twistTurns(in.motion.twist, in.dtMs);
  turned -= floorf(turned);
  const float p1 = angle(in.timeMs, 9001), p2 = angle(in.timeMs, 13999), p3 = angle(in.timeMs, 17011),
              p4 = angle(in.timeMs, 23003);
  for (uint8_t around = 0; around < AROUND; around++) {
    const float a = TWO_PI * ((float)around / AROUND + turned);
    for (uint8_t along = 0; along < ALONG; along++) {
      const float y = (float)along;
      const float wave = 0.6f * sinf(y * 0.26f + p1 + 1.2f * sinf(a + p4)) + 0.4f * sinf(y * 0.11f - p2 + a);
      float level = (wave - 0.05f) / 0.75f;
      level = level < 0 ? 0 : level > 1 ? 1 : level;
      level = level * level * (3.0f - 2.0f * level);
      float q = 0.5f + 0.5f * sinf(y * 0.07f + p3 + 0.5f * a);
      q *= sqrtf(q);  // violet is the rare one
      out.at(around, along) = dim(sky(q), (uint8_t)(255.0f * level));
    }
  }
  const Rgb c = dim(sky(0.5f + 0.5f * sinf(p3)), 150);
  star.fill({c.r, c.g, c.b, 0});
}

const Effect AURORA = {"aurora", "aurora", reset, render};

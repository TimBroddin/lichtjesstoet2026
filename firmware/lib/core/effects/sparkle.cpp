// Glitter in the wand's colour that twinkles by itself. Each spark swells and
// fades softly. Moving the wand adds at most half as many again.
#include <cmath>

#include "effect.h"

struct Spark {
  bool on;
  uint8_t around, along;
  float age, life;  // seconds
  Rgb colour;
};
static const int MAX = 64;
static const float PER_SECOND = 25.0f;

static Spark sparks[MAX];
static Rng rng;
static uint32_t owed;
static float due;  // sparks owed, as a fraction

static void reset(uint32_t seed) {
  rng.seed(seed);
  owed = 0;
  due = 0;
  for (Spark& s : sparks) s.on = false;
}

static void step(const EffectInput& in) {
  const float dt = STEP_MS / 1000.0f;
  for (Spark& s : sparks) {
    if (!s.on) continue;
    s.age += dt;
    if (s.age >= s.life) s.on = false;
  }
  const float m = in.motion.movement < 0 ? 0 : in.motion.movement > 1 ? 1 : in.motion.movement;
  due += PER_SECOND * (1.0f + 0.5f * m) * dt;
  while (due >= 1.0f) {
    due -= 1.0f;
    for (Spark& s : sparks) {
      if (s.on) continue;
      s = {true, (uint8_t)rng.below(AROUND), (uint8_t)rng.below(ALONG), 0, 0.6f + 0.6f * rng.unit(),
           rng.below(5) == 0 ? Rgb{255, 255, 255} : in.ownColour};
      break;
    }
  }
}

static void render(const EffectInput& in, Frame& out, Star&) {
  owed += in.dtMs;
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) step(in);
  if (owed >= STEP_MS) owed = 0;
  out.fill({0, 0, 0});
  for (const Spark& s : sparks) {
    if (!s.on) continue;
    const float level = sinf(3.1415927f * s.age / s.life);
    Rgb& p = out.at(s.around, s.along);
    p = lighter(p, dim(s.colour, (uint8_t)(255.0f * level)));
  }
}

const Effect SPARKLE = {"sparkle", "spark", reset, render};

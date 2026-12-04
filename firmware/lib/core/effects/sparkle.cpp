// Dark and calm when still; shaking fills it with glitter in the wand's colour.
#include "effect.h"

static Frame glitter;
static Rng rng;
static uint32_t owed;
static float due;  // sparks owed, as a fraction

static void reset(uint32_t seed) {
  rng.seed(seed);
  owed = 0;
  due = 0;
  glitter.fill({0, 0, 0});
}

static void step(const EffectInput& in) {
  for (auto& row : glitter.px)
    for (auto& p : row) p = dim(p, 204);  // fades to 80 % each step
  const float shake = in.motion.shake < 0 ? 0 : in.motion.shake > 1 ? 1 : in.motion.shake;
  due += (2.0f + 150.0f * shake) * (STEP_MS / 1000.0f);
  const uint8_t level = shake < 0.05f ? 64 : 255;  // a still wand only twinkles faintly
  while (due >= 1.0f) {
    due -= 1.0f;
    const Rgb c = rng.below(5) == 0 ? Rgb{255, 255, 255} : in.ownColour;
    glitter.at((uint8_t)rng.below(AROUND), (uint8_t)rng.below(ALONG)) = dim(c, level);
  }
}

static void render(const EffectInput& in, Frame& out) {
  owed += in.dtMs;
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) step(in);
  if (owed >= STEP_MS) owed = 0;
  out = glitter;
}

const Effect SPARKLE = {"sparkle", "spar", reset, render};

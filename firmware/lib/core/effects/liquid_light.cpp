// Light that pools at the low end and sloshes when the wand is tipped. Moving
// the wand only ripples its surface a little.
#include <cmath>

#include "effect.h"

static const float LENGTH = 0.45f * ALONG;  // how much of the tube the liquid fills
static const float TRAVEL = ALONG - LENGTH;
static const float SPRING = 60.0f;  // per s^2: sloshes at a bit over 1 Hz
static const float DAMPING = 5.0f;  // per s

static float low;  // where the liquid's lower edge is, in LEDs from the handle
static float speed;
static float ripple;  // movement, smoothed
static uint32_t owed;
static bool placed;

static void reset(uint32_t) {
  owed = 0;
  speed = 0;
  ripple = 0;
  placed = false;
}

static float restingPlace(float up) {
  const float u = up > 1 ? 1 : up < -1 ? -1 : up;
  return (1.0f - u) / 2.0f * TRAVEL;
}

static void step(const Motion& m) {
  const float dt = STEP_MS / 1000.0f;
  const float acc = SPRING * (restingPlace(m.up) - low) - DAMPING * speed;
  ripple += ((m.movement > 1 ? 1 : m.movement < 0 ? 0 : m.movement) - ripple) * 0.05f;
  speed += acc * dt;
  low += speed * dt;
  if (low < -1) {
    low = -1;
    speed = -0.4f * speed;
  }
  if (low > TRAVEL + 1) {
    low = TRAVEL + 1;
    speed = -0.4f * speed;
  }
}

static void render(const EffectInput& in, Frame& out, Star&) {
  if (!placed) {
    low = restingPlace(in.motion.up);
    placed = true;
  }
  owed += in.dtMs;
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) step(in.motion);
  if (owed >= STEP_MS) owed = 0;

  // The surface is never quite still: both edges breathe 1.5 LEDs over 3 s,
  // and up to 1 LED more while the wand moves.
  const float breath = (1.5f + ripple) * sinf((float)(in.timeMs % 3000) * (6.2831853f / 3000.0f));
  const float from = low - breath, to = low + LENGTH + breath;
  for (uint8_t along = 0; along < ALONG; along++) {
    // How much of this ring is under the surface, 0 .. 1.
    float cover = fminf(to, along + 1.0f) - fmaxf(from, (float)along);
    cover = cover < 0 ? 0 : cover > 1 ? 1 : cover;
    // A slow shimmer along the depth, and a brighter line at each surface.
    const float shimmer = 0.75f + 0.25f * sinf(along * 0.9f + (float)(in.timeMs % 6283) * 0.002f);
    Rgb c = dim(in.ownColour, (uint8_t)(255.0f * cover * shimmer));
    const bool atSurface = fabsf(along + 0.5f - from) < 0.75f || fabsf(along + 0.5f - to) < 0.75f;
    if (atSurface && cover > 0) c = added(c, dim({255, 255, 255}, (uint8_t)(90.0f * cover)));
    out.ring(along, c);
  }
}

const Effect LIQUID_LIGHT = {"liquid light", "liquid", reset, render};

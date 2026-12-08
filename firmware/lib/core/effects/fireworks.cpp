// A gold spark climbs from the handle to the tip. At the top the star bursts,
// white for an instant and then one bright colour, while sparks of that
// colour fall back down the top of the tube. A rocket goes up by itself every
// few seconds, and raising the wand sends one at once.
#include <cmath>

#include "effect.h"

static const float CLIMB_MS = 1000.0f;
static const float BURST_MS = 1300.0f;
static const float WHITE_MS = 100.0f;
static const int SPARKS = 18;
static const Rgb GOLD = {255, 170, 40};

struct Ember {
  float around, speed, bright;
};

static Rng rng;
static uint32_t owed;
static float untilLaunchMs;  // counts down while no rocket is climbing
static bool climbing;
static float climbMs;
static float rocketAround;
static bool bursting;
static float burstMs;
static Rgb burstColour;
static Ember sparks[SPARKS];

static void reset(uint32_t seed) {
  rng.seed(seed);
  owed = 0;
  untilLaunchMs = 300;
  climbing = false;
  bursting = false;
}

static void launch() {
  climbing = true;
  climbMs = 0;
  rocketAround = rng.unit() * AROUND;
  // From launch to launch 2.5 to 4.5 s.
  untilLaunchMs = 2500.0f + 2000.0f * rng.unit();
}

static void burst() {
  bursting = true;
  burstMs = 0;
  burstColour = hsv((uint8_t)rng.below(256), 255, 255);
  for (Ember& s : sparks) s = {rng.unit() * AROUND, 6.0f + 10.0f * rng.unit(), 0.6f + 0.4f * rng.unit()};
}

static void step(bool raised) {
  untilLaunchMs -= STEP_MS;
  if (!climbing && (raised || untilLaunchMs <= 0)) launch();
  if (climbing) {
    climbMs += STEP_MS;
    if (climbMs >= CLIMB_MS) {
      climbing = false;
      burst();
    }
  }
  if (bursting) {
    burstMs += STEP_MS;
    if (burstMs >= BURST_MS) bursting = false;
  }
}

static void render(const EffectInput& in, Frame& out, Star& star) {
  owed += in.dtMs;
  bool raised = in.motion.raise;
  if (owed < STEP_MS && raised && !climbing) launch();  // a raise is never lost to a short frame
  for (uint32_t n = 0; owed >= STEP_MS && n < STEPS_MAX; n++, owed -= STEP_MS) {
    step(raised);
    raised = false;
  }
  if (owed >= STEP_MS) owed = 0;

  out.fill({0, 0, 0});
  star.fill({0, 0, 0, 0});
  if (climbing) {
    const float head = (ALONG - 1) * climbMs / CLIMB_MS;
    addPoint(out, rocketAround, head, GOLD);
    for (int k = 1; k <= 3; k++) addPoint(out, rocketAround, head - (float)k, dim(GOLD, (uint8_t)(120 >> k)));
  }
  if (bursting) {
    const float t = burstMs / 1000.0f;  // seconds since the burst
    const float left = 1.0f - burstMs / BURST_MS;
    const float fade = left * sqrtf(left);
    for (const Ember& s : sparks) {
      // Each spark slows as it falls, and none gets past the top third.
      const float fallen = s.speed * (t - 0.35f * t * t);
      addPoint(out, s.around, (ALONG - 1) - fallen, dim(burstColour, (uint8_t)(255.0f * fade * s.bright)));
    }
    const Rgb c = dim(burstColour, (uint8_t)(255.0f * fade));
    star.fill({c.r, c.g, c.b, 0});
    if (burstMs < WHITE_MS) star.fill({255, 255, 255, 255});
  }
}

const Effect FIREWORKS = {"fireworks", "firewk", reset, render};

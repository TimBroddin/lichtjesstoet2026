// A string of small bulbs at fixed places, in five colours. Each breathes at
// its own pace between faint and full, and now and then one changes colour.
// Bulbs twinkle white for a moment, a few when the wand is held still and many
// when it is carried. Turning the wrist turns the string round the tube.
// Raising the wand sends a wave from handle to tip that lights every bulb and
// gives it a new colour, and ends in the star. The star glows warm white.
#include <cmath>
#include <cstdlib>

#include "effect.h"

struct Bulb {
  uint8_t around, along;
  uint8_t colour;
  float phase;    // 0 .. 1; 0 is the faintest moment
  float period;   // seconds
  float twinkle;  // seconds left of a twinkle; 0 when there is none
};
static const int MAX = 30;
static const float FAINT = 0.12f;
static const float TWINKLE_S = 0.4f;
// Twinkles per bulb per second: held still, and added by a calm movement.
static const float TWINKLES_STILL = 0.04f, TWINKLES_MOVING = 0.40f;
static const float WAVE_S = 0.8f;       // a raise's wave, handle to tip
static const float STAR_FLASH_S = 0.7f;
// red, green, gold, blue, pink
static const Rgb COLOURS[5] = {{255, 0, 0}, {0, 255, 0}, {255, 150, 0}, {0, 60, 255}, {255, 40, 120}};
static const Rgb TWINKLE = {255, 255, 255};

static Bulb bulbs[MAX];
static int count;
static Rng rng;
static float starPhase;
static float turned;     // how far twisting has turned the string, in turns
static float waveFront;  // where a raise's wave is, in LEDs from the handle; below 0 when there is none
static float starFlash;  // seconds left of the star's flash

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
  turned = 0;
  waveFront = -1;
  starFlash = 0;
  for (int tries = 0; tries < 2000 && count < MAX; tries++) {
    const uint8_t around = (uint8_t)rng.below(AROUND), along = (uint8_t)rng.below(ALONG);
    if (tooClose(around, along)) continue;
    bulbs[count++] = {around, along, (uint8_t)rng.below(5), rng.unit(), 1.4f + 1.6f * rng.unit(), 0};
  }
}

static void newColour(Bulb& b) { b.colour = (uint8_t)((b.colour + 1 + rng.below(4)) % 5); }

static void render(const EffectInput& in, Frame& out, Star& star) {
  const float dt = (float)(in.dtMs > 100 ? 100 : in.dtMs) / 1000.0f;
  const float m = in.motion.movement < 0 ? 0 : in.motion.movement > 1 ? 1 : in.motion.movement;
  turned += twistTurns(in.motion.twist, in.dtMs);
  turned -= floorf(turned);

  // A raise starts a wave, unless one is still on its way.
  float waveFrom = 0, waveTo = -1;
  if (in.motion.raise && waveFront < 0) waveFront = 0;
  if (waveFront >= 0) {
    waveFrom = waveFront;
    waveFront += ALONG / WAVE_S * dt;
    waveTo = waveFront;
    if (waveFront >= ALONG) {
      waveFront = -1;
      starFlash = STAR_FLASH_S;
    }
  }

  out.fill({0, 0, 0});
  const float chance = (TWINKLES_STILL + TWINKLES_MOVING * m) * dt;
  for (int i = 0; i < count; i++) {
    Bulb& b = bulbs[i];
    b.phase += dt / b.period;
    if (b.phase >= 1.0f) {
      b.phase -= 1.0f;
      // At its faintest a bulb often comes back in another colour.
      if (rng.below(2) == 0) newColour(b);
    }
    if (b.twinkle > 0) {
      b.twinkle -= dt;
      if (b.twinkle < 0) b.twinkle = 0;
    } else if (rng.unit() < chance) {
      b.twinkle = TWINKLE_S;
    }
    if ((float)b.along >= waveFrom && (float)b.along < waveTo) {
      b.twinkle = TWINKLE_S;
      newColour(b);
    }
    const float level = FAINT + (1.0f - FAINT) * (0.5f - 0.5f * cosf(6.2831853f * b.phase));
    Rgb c = dim(COLOURS[b.colour], (uint8_t)(255.0f * level));
    if (b.twinkle > 0) c = mix(c, TWINKLE, (uint8_t)(255.0f * sinf(3.1415927f * b.twinkle / TWINKLE_S)));
    // The same way round as the candy cane's stripes.
    addPoint(out, (float)b.around - AROUND * turned, (float)b.along, c);
  }

  starPhase += dt / 7.0f;
  if (starPhase >= 1.0f) starPhase -= 1.0f;
  const float glow = 0.8f + 0.2f * sinf(6.2831853f * starPhase);
  Rgbw s = {(uint8_t)(50 * glow), (uint8_t)(20 * glow), 0, (uint8_t)(190 * glow)};
  if (starFlash > 0) {
    s = mix(s, Rgbw{120, 60, 0, 255}, (uint8_t)(255.0f * starFlash / STAR_FLASH_S));
    starFlash -= dt;
  }
  star.fill(s);
}

const Effect FAIRY_LIGHTS = {"fairy lights", "fairy", reset, render};

// Red and white stripes that wind round the tube and turn slowly, on the
// clock. Turning the wrist turns the stripes with it.
#include <cmath>

#include "effect.h"

static const uint32_t TURN_MS = 6000;      // once round
static const float WIND_PER_LED = 0.5f;    // a stripe goes once round in 16 LEDs
static const Rgb RED = {255, 0, 0};
static const Rgb WHITE = {153, 153, 153};  // held back, so the power cap leaves the red strong

static float turned;  // how far twisting has turned the stripes, in turns

static void reset(uint32_t) { turned = 0; }

static void render(const EffectInput& in, Frame& out, Star& star) {
  turned += twistTurns(in.motion.twist, in.dtMs);
  turned -= floorf(turned);
  const float phase = AROUND * ((float)(in.timeMs % TURN_MS) / (float)TURN_MS + turned);
  for (uint8_t along = 0; along < ALONG; along++)
    for (uint8_t around = 0; around < AROUND; around++) {
      // Where this LED is across the pair of stripes: 0 .. 8, red centred on 2.
      float s = (float)around + WIND_PER_LED * (float)along + phase;
      s -= AROUND * floorf(s / AROUND);
      float fromRed = fabsf(s - 2.0f);
      if (fromRed > AROUND / 2) fromRed = AROUND - fromRed;
      // Red up to 1.5 LEDs from its centre, white from 2.5, a soft edge between.
      float k = fromRed - 1.5f;
      k = k < 0 ? 0 : k > 1 ? 1 : k;
      out.at(around, along) = {(uint8_t)(RED.r + (WHITE.r - RED.r) * k), (uint8_t)(WHITE.g * k), (uint8_t)(WHITE.b * k)};
    }
  // The star: white in the middle, red and white in turn around it.
  star.led[0] = {0, 0, 0, 140};
  for (uint8_t i = 1; i < STAR_LEDS; i++) star.led[i] = i % 2 ? Rgbw{220, 0, 0, 0} : Rgbw{0, 0, 0, 110};
}

const Effect CANDY_CANE = {"candy cane", "cane", reset, render};

// A rainbow that winds around the tube. With the tip up it follows the clock,
// so wands that are together stay in step; level it stands still; tip down it
// runs backwards.
#include <cmath>

#include "effect.h"

static const float HUE_PER_MS = 256.0f / 4000.0f;  // once round in 4 s
static float tilt;  // how far tilting has moved the rainbow away from the clock, in hue steps

static void reset(uint32_t) { tilt = 0; }

static void render(const EffectInput& in, Frame& out, Star&) {
  tilt = fmodf(tilt + (in.motion.up - 1.0f) * (float)in.dtMs * HUE_PER_MS, 256.0f);
  const uint32_t clockHue = (uint32_t)((uint64_t)in.timeMs * 256 / 4000);
  const uint8_t phase = (uint8_t)(int32_t)(clockHue + (int32_t)lroundf(tilt));
  for (uint8_t along = 0; along < ALONG; along++)
    for (uint8_t around = 0; around < AROUND; around++)
      out.at(around, along) = hsv((uint8_t)(phase + around * 32 + along * 8), 255, 255);
}

const Effect RAINBOW_SPIRAL = {"rainbow spiral", "rain", reset, render};

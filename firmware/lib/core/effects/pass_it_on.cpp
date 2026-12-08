// A band of colour runs up one wand, then the next, then the next. Alone it
// loops on the one wand.
#include "effect.h"

static const uint32_t SLOT_MS = 2000;
static const int BAND = 10;

static void reset(uint32_t) {}

static void render(const EffectInput& in, Frame& out, Star&) {
  const uint8_t count = in.wandCount ? in.wandCount : 1;
  const uint32_t cycleMs = (uint32_t)count * SLOT_MS;
  const uint32_t t = in.timeMs % cycleMs;
  const uint32_t slotStart = (uint32_t)(in.wandIndex % count) * SLOT_MS;
  const Rgb rest = dim(in.ownColour, 15);
  out.fill(rest);
  if (t < slotStart || t >= slotStart + SLOT_MS) return;
  const float head = -BAND + (float)(ALONG + BAND) * (float)(t - slotStart) / (float)SLOT_MS;
  const uint8_t hue = (uint8_t)((in.timeMs / cycleMs) * 40);
  for (uint8_t along = 0; along < ALONG; along++) {
    const float behind = head - (float)along;
    if (behind < 0 || behind >= BAND) continue;
    const uint8_t v = (uint8_t)(255.0f * (1.0f - behind / BAND));
    out.ring(along, lighter(rest, hsv(hue, 255, v)));
  }
}

const Effect PASS_IT_ON = {"pass it on", "pass", reset, render};

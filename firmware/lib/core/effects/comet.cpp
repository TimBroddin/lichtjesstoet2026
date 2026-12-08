// A bright head with a fading tail spirals from the handle to the tip, and the
// star flashes when it arrives. On the clock, so wands that are together
// launch at the same moment.
#include <cmath>

#include "effect.h"

static const uint32_t CYCLE_MS = 3000;
static const float FLIGHT_MS = 2000.0f;  // handle to tip
static const float TAIL = 10.0f;         // LEDs
static const float TURNS_PER_LED = 0.75f;  // the path winds three times round the tube
static const float FADE_MS = 900.0f;     // the star's flash

static void reset(uint32_t) {}

static void render(const EffectInput& in, Frame& out, Star& star) {
  const float t = (float)(in.timeMs % CYCLE_MS);
  const float head = -1.0f + (ALONG + 1.0f) * t / FLIGHT_MS;  // runs on past the tip, so the tail follows it out
  out.fill({0, 0, 0});
  for (uint8_t along = 0; along < ALONG; along++) {
    const float behind = head - (float)along;
    if (behind <= -1.0f || behind >= TAIL) continue;
    // The path is fixed; the light slides along it.
    const float around = TURNS_PER_LED * (float)along;
    if (behind < 0) {  // the head arriving
      const uint8_t v = (uint8_t)(255.0f * (1.0f + behind));
      addPoint(out, around, along, {v, v, v});
      continue;
    }
    const float tail = (1.0f - behind / TAIL) * (1.0f - behind / TAIL);
    const float core = behind < 1.5f ? 1.0f - behind / 1.5f : 0.0f;  // white at the head
    addPoint(out, around, along, added(dim(in.ownColour, (uint8_t)(255.0f * tail)), dim({255, 255, 255}, (uint8_t)(255.0f * core))));
    if (core > 0) {  // the wand's colour around the head
      const Rgb halo = dim(in.ownColour, (uint8_t)(110.0f * core));
      addPoint(out, around - 1.0f, along, halo);
      addPoint(out, around + 1.0f, along, halo);
    }
  }
  // The star: faint while the comet flies, a flash when it arrives.
  const float arrived = t - FLIGHT_MS;
  float level = 0;
  if (arrived >= 0 && arrived < FADE_MS) level = (1.0f - arrived / FADE_MS) * (1.0f - arrived / FADE_MS);
  const Rgb c = lighter(dim(in.ownColour, 22), dim(in.ownColour, (uint8_t)(255.0f * level)));
  star.fill({c.r, c.g, c.b, (uint8_t)(200.0f * level * level)});
}

const Effect COMET = {"comet", "comet", reset, render};

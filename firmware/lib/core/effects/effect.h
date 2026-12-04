// What every effect is given and what it must do.
#pragma once
#include <cstdint>

#include "../frame.h"

struct Motion {
  float up;     // +1 tip up, -1 handle up, 0 level
  float shake;  // 0 still .. 1 shaken hard
  bool flick;   // true for the one frame in which a flick was detected
};
// What an effect gets when the wand has no motion sensor.
constexpr Motion NO_SENSOR_MOTION = {1.0f, 0.4f, false};

struct EffectInput {
  uint32_t timeMs;  // the wand's clock; shared between wands that are together
  uint32_t dtMs;    // time since the previous frame
  Motion motion;
  Rgb ownColour;
  uint8_t wandCount;  // wands in the group, this one included
  uint8_t wandIndex;  // this wand's place in the group, 0 .. wandCount - 1
};

struct Effect {
  const char* name;
  const char* shortName;                              // at most 4 letters, for the remote's screen
  void (*reset)(uint32_t seed);                       // called when the effect becomes current
  void (*render)(const EffectInput& in, Frame& out);  // must fill every pixel
};

extern const Effect RAINBOW_SPIRAL, FIRE, LIQUID_LIGHT, SPARKLE, PASS_IT_ON;
extern const Effect* const EFFECTS[];
extern const uint8_t EFFECT_COUNT;

// For the remote, which has no effect code: the short name of effect i.
const char* effectShortName(uint8_t i);

// A small random number generator, so effects are repeatable in tests.
struct Rng {
  uint32_t s = 1;
  void seed(uint32_t v) { s = v ? v : 1; }
  uint32_t next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  // 0 .. n - 1
  uint32_t below(uint32_t n) { return next() % n; }
  // 0 .. 1
  float unit() { return (next() >> 8) * (1.0f / 16777216.0f); }
};

// Effects that keep state advance it in fixed steps of this many milliseconds,
// and take at most STEPS_MAX of them per frame: the rest of a long gap is dropped.
constexpr uint32_t STEP_MS = 16;
constexpr uint32_t STEPS_MAX = 8;

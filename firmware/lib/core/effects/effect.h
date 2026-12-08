// What every effect is given and what it must do.
#pragma once
#include <cstdint>

#include "../frame.h"

// Nothing here grows when the wand is moved faster or harder than calmly: the
// wands are not to be shaken.
struct Motion {
  float up;        // +1 tip up, -1 handle up, 0 level
  float movement;  // 0 still .. 1 a calm movement (a walking sway); never more than 1
  float twist;     // degrees per second about the wand's long axis, signed
  bool raise;      // true for the one frame in which the wand was raised to the sky
};
// What an effect gets when the wand has no motion sensor.
constexpr Motion NO_SENSOR_MOTION = {1.0f, 0.4f, 0.0f, false};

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
  const char* shortName;         // at most 6 letters, for the remote's screen
  void (*reset)(uint32_t seed);  // called when the effect becomes current
  // Must fill every pixel of the panel. The star arrives filled with the
  // wand's colour at half; an effect that wants something else changes it.
  void (*render)(const EffectInput& in, Frame& out, Star& star);
};

extern const Effect RAINBOW_SPIRAL, FIRE, LIQUID_LIGHT, SPARKLE, PASS_IT_ON;
extern const Effect SNOW, COMET, FAIRY_LIGHTS, AURORA, FIREWORKS, CANDY_CANE;
extern const Effect* const EFFECTS[];
extern const uint8_t EFFECT_COUNT;

// For the remote, which has no effect code: the short name of effect i.
const char* effectShortName(uint8_t i);
// And its name as the remote's menu shows it.
const char* effectName(uint8_t i);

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

// A point of light at a place between LEDs: shared among the up to four
// nearest, so it can move smoothly. `around` wraps round the tube.
void addPoint(Frame& f, float around, float along, Rgb c);

// How far twisting the wand turns a picture during this frame, in turns of the
// tube. A slow twist is taken to be the sensor's noise and ignored.
float twistTurns(float twistDps, uint32_t dtMs);

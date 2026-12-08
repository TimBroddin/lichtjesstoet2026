// Turns raw accelerometer and gyro readings into what the effects want to know.
#pragma once
#include <cstdint>

#include "effects/effect.h"

// One reading. The sensor is fixed with its X arrow pointing toward the tip.
struct ImuSample {
  float ax, ay, az;  // g
  float gx, gy, gz;  // degrees per second
};

class MotionTracker {
 public:
  Motion update(const ImuSample& s, uint32_t dtMs);

 private:
  float up_ = 1.0f;
  uint32_t calmMs_ = 100000;  // how long the pull has now been about 1 g
  float movement_ = 0.0f;
  float twist_ = 0.0f;
  // What the sensor reads when the wand is still: never exactly 1 g and zero.
  // Learnt slowly, and kept within what a sensor's error can be, so that a
  // wand switched on in a moving hand does not take the movement for its zero.
  float restG_ = 1.0f;
  float restGyro_[3] = {0, 0, 0};
  uint32_t lowMs_ = 0;   // how long the tip has now pointed below level
  bool wasLow_ = false;  // it did so for RAISE_LOW_MS since the last raise
  uint32_t sinceRaise_ = 100000;
};

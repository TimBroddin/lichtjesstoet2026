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
  float shake_ = 0.0f;
  bool armed_ = true;       // the turn rate has dropped since the last flick
  uint32_t sinceFlick_ = 100000;
};

#include "motion.h"

#include <cmath>

#include "config.h"

Motion MotionTracker::update(const ImuSample& s, uint32_t dtMs) {
  const float dt = (float)dtMs / 1000.0f;

  // Up: the part of gravity along the wand, smoothed over about 0.15 s.
  float ax = s.ax > 1 ? 1 : s.ax < -1 ? -1 : s.ax;
  const float follow = dt / (0.15f + dt);
  up_ += (ax - up_) * follow;

  // Shake: how far the acceleration is from plain gravity, plus how fast the
  // wand is turning. Rises at once, dies away over about 0.6 s.
  const float g = sqrtf(s.ax * s.ax + s.ay * s.ay + s.az * s.az);
  const float turn = sqrtf(s.gx * s.gx + s.gy * s.gy + s.gz * s.gz);
  float now = fabsf(g - 1.0f) / 1.5f + turn / 700.0f;
  if (now > 1) now = 1;
  shake_ -= shake_ * (dt / (0.6f + dt));
  if (now > shake_) shake_ = now;

  // Flick: a sharp turn about an axis across the wand. It counts once, and not
  // again until the turning has dropped and FLICK_GAP_MS has passed.
  const float swing = sqrtf(s.gy * s.gy + s.gz * s.gz);
  sinceFlick_ += dtMs;
  bool flick = false;
  if (swing < FLICK_RELEASE_DPS) armed_ = true;
  if (armed_ && swing >= FLICK_DPS && sinceFlick_ >= FLICK_GAP_MS) {
    flick = true;
    armed_ = false;
    sinceFlick_ = 0;
  }
  return {up_, shake_, flick};
}

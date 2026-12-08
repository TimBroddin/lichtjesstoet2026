#include "motion.h"

#include <cmath>

#include "config.h"

static float clamped(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// The sensor's zero: the average of what it reads over about 20 s, taking no
// reading for more than a sensor's error can be.
static void learnRest(float& rest, float reading, float lo, float hi, float dt) {
  rest += (clamped(reading, lo, hi) - rest) * (dt / (20.0f + dt));
}

Motion MotionTracker::update(const ImuSample& s, uint32_t dtMs) {
  const float dt = (float)dtMs / 1000.0f;
  const float g = sqrtf(s.ax * s.ax + s.ay * s.ay + s.az * s.az);
  const float gyro[3] = {s.gx, s.gy, s.gz};
  learnRest(restG_, g, 1.0f - REST_G_MAX, 1.0f + REST_G_MAX, dt);
  float turn[3];
  for (int i = 0; i < 3; i++) {
    learnRest(restGyro_[i], gyro[i], -REST_GYRO_MAX_DPS, REST_GYRO_MAX_DPS, dt);
    turn[i] = gyro[i] - restGyro_[i];
  }

  // Up: the direction of gravity along the wand, smoothed over about 0.15 s.
  // The pull of a hand is not gravity. A reading says where gravity is only
  // when the pull has been about 1 g for a moment: a wand pumped along its
  // length passes 1 g only briefly, so it is not taken to tip over.
  calmMs_ = g > 0.8f && g < 1.2f ? calmMs_ + dtMs : 0;
  if (calmMs_ >= GRAVITY_CALM_MS) up_ += (clamped(s.ax / g, -1, 1) - up_) * (dt / (0.15f + dt));

  // Movement: how far the acceleration is from plain gravity, or how fast the
  // wand is turning, whichever is more. Full at a calm sway and never more.
  // Rises at once, dies away over about 0.6 s.
  const float turning = sqrtf(turn[0] * turn[0] + turn[1] * turn[1] + turn[2] * turn[2]);
  float now = fabsf(g - restG_) / MOVEMENT_FULL_G;
  if (turning / MOVEMENT_FULL_DPS > now) now = turning / MOVEMENT_FULL_DPS;
  if (now > 1) now = 1;
  movement_ -= movement_ * (dt / (0.6f + dt));
  if (now > movement_) movement_ = now;

  // Twist: the turn about the wand's own axis, smoothed over about 0.1 s and
  // no more than a calm turn of the wrist.
  twist_ += (clamped(turn[0], -TWIST_MAX_DPS, TWIST_MAX_DPS) - twist_) * (dt / (0.1f + dt));

  // Raise: the tip comes up to the sky after having pointed below level for a
  // moment. How fast does not matter.
  sinceRaise_ += dtMs;
  bool raise = false;
  lowMs_ = up_ <= RAISE_FROM ? lowMs_ + dtMs : 0;
  if (lowMs_ >= RAISE_LOW_MS) wasLow_ = true;
  if (up_ >= RAISE_UP && wasLow_) {
    wasLow_ = false;
    if (sinceRaise_ >= RAISE_GAP_MS) {
      raise = true;
      sinceRaise_ = 0;
    }
  }
  return {up_, movement_, twist_, raise};
}

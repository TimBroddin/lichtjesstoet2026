#include <cmath>

#include "effect.h"

void addPoint(Frame& f, float around, float along, Rgb c) {
  around -= AROUND * floorf(around / AROUND);
  const int x0 = (int)around % AROUND;
  const float fx = around - floorf(around);
  const int x1 = (x0 + 1) % AROUND;
  const float fl = floorf(along);
  const int y0 = (int)fl;
  const float fy = along - fl;
  const auto put = [&](int x, int y, float share) {
    if (y < 0 || y >= ALONG || share <= 0) return;
    Rgb& p = f.at((uint8_t)x, (uint8_t)y);
    p = added(p, dim(c, (uint8_t)(255.0f * share + 0.5f)));
  };
  put(x0, y0, (1 - fx) * (1 - fy));
  put(x1, y0, fx * (1 - fy));
  put(x0, y0 + 1, (1 - fx) * fy);
  put(x1, y0 + 1, fx * fy);
}

// Twice the wrist's own turn, so a small, slow twist is already seen.
static const float TWIST_GAIN = 2.0f;
static const float TWIST_NOISE_DPS = 5.0f;

float twistTurns(float twistDps, uint32_t dtMs) {
  if (fabsf(twistDps) < TWIST_NOISE_DPS) return 0;
  if (dtMs > 100) dtMs = 100;
  return twistDps / 360.0f * TWIST_GAIN * (float)dtMs / 1000.0f;
}

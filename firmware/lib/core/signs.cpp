#include "signs.h"

#include <cmath>
#include <initializer_list>

static const Rgb WHITE = {255, 255, 255};
static const float MIDDLE = ALONG / 2.0f;

static float progress(uint32_t tMs) { return tMs >= SIGN_MS ? 1.0f : (float)tMs / SIGN_MS; }

// Lights every ring whose middle is less than `half` from `centre`.
static void band(Frame& out, float centre, float half) {
  for (uint8_t along = 0; along < ALONG; along++)
    if (fabsf(along + 0.5f - centre) < half) out.ring(along, WHITE);
}

void renderTogetherSign(uint32_t tMs, Frame& out) {
  out.fill({0, 0, 0});
  const float p = progress(tMs);
  for (float start : {5.0f, 16.0f, 27.0f}) band(out, start + (MIDDLE - start) * p, 2.0f);
}

void renderSoloSign(uint32_t tMs, Frame& out) {
  out.fill({0, 0, 0});
  band(out, MIDDLE, 14.0f - 13.5f * progress(tMs));
}

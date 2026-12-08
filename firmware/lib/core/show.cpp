#include "show.h"

#include <cmath>

#include "config.h"

static const Rgb GOLD = {255, 190, 70};
static const float BAND = 4.0f;  // half the band's length, in LEDs

static uint8_t level8(float v) { return (uint8_t)(255.0f * (v < 0 ? 0 : v > 1 ? 1 : v)); }

// A number that looks random but is always the same for the same pixel.
static uint32_t scramble(uint32_t v) {
  v ^= v >> 16;
  v *= 0x7feb352du;
  v ^= v >> 15;
  v *= 0x846ca68bu;
  return v ^ (v >> 16);
}

void renderShow(uint32_t tMs, uint8_t index, uint8_t count, Frame& frame, Star& star) {
  if (tMs >= SHOW_MS) return;
  if (count == 0) count = 1;
  index = (uint8_t)(index % count);

  // How much of the effect is left under the show.
  float keep = 0;
  if (tMs < 1000) keep = 1.0f - (float)tMs / 1000.0f;
  if (tMs >= 9000) keep = (float)(tMs - 9000) / 1000.0f;
  const uint8_t k = level8(keep);
  for (auto& row : frame.px)
    for (Rgb& p : row) p = dim(p, k);
  for (Rgbw& l : star.led) {
    const Rgb c = dim({l.r, l.g, l.b}, k);
    l = {c.r, c.g, c.b, (uint8_t)((uint16_t)l.w * k / 255)};
  }

  if (tMs >= 1000 && tMs < 7000) {
    // The wave: this wand's turn comes round every `count` turns.
    const uint32_t t = tMs - 1000;
    if ((t / SHOW_TURN_MS) % count != index) return;
    const float head = -BAND + (ALONG + 2.0f * BAND) * (float)(t % SHOW_TURN_MS) / (float)SHOW_TURN_MS;
    for (uint8_t along = 0; along < ALONG; along++) {
      const float away = fabsf((float)along - head);
      if (away >= BAND) continue;
      frame.ring(along, dim(GOLD, level8(1.0f - away / BAND)));
    }
    // The star lights as the band reaches the tip.
    const float atTip = 1.0f - fabsf((float)(ALONG - 1) - head) / BAND;
    if (atTip > 0) star.fill({0, 0, 0, level8(atTip * 0.8f)});
    return;
  }
  if (tMs >= 7000 && tMs < 9000) {
    // The burst: it swells and dies over 0.3 s at each end.
    const float in = (float)(tMs - 7000) / 300.0f, out = (float)(9000 - tMs) / 300.0f;
    const float swell = in < out ? (in < 1 ? in : 1) : (out < 1 ? out : 1);
    const float seconds = (float)(tMs - 7000) / 1000.0f;
    for (uint8_t along = 0; along < ALONG; along++)
      for (uint8_t around = 0; around < AROUND; around++) {
        const uint32_t r = scramble((uint32_t)along * AROUND + around + 1);
        // Each LED twinkles at its own pace, between once and twice a second.
        const float pace = 6.0f + (float)(r & 0xFF) * (6.0f / 255.0f);
        const float wave = sinf(seconds * pace + (float)((r >> 8) & 0xFF) * (6.2831853f / 255.0f));
        if (wave <= 0) continue;
        const Rgb c = ((r >> 16) & 3) == 0 ? Rgb{255, 255, 255} : GOLD;
        frame.at(around, along) = dim(c, level8(wave * wave * swell));
      }
    star.fill({level8(swell), level8(swell), level8(swell), level8(swell)});
  }
}

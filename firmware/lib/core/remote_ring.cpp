#include "remote_ring.h"

void remoteRing(const RemoteView& v, uint32_t nowMs, Rgb out[RING_LIGHTS]) {
  for (uint8_t i = 0; i < RING_LIGHTS; i++) out[i] = {0, 0, 0};
  if (v.light == LIGHT_DARK) return;
  const uint8_t level = v.light == LIGHT_DIM ? RING_LEVEL / 2 : RING_LEVEL;
  const Rgb white = {level, level, level};
  const Rgb red = {level, 0, 0};

  if (v.justSent) {
    for (uint8_t i = 0; i < RING_LIGHTS; i++) out[i] = white;
    return;
  }
  if (v.wandCount == 0) {
    out[(nowMs / RING_STEP_MS) % RING_LIGHTS] = white;
    return;
  }
  const uint8_t wands = v.wandCount > REMOTE_MAX_WANDS ? REMOTE_MAX_WANDS : v.wandCount;
  const uint8_t share = (uint8_t)(RING_LIGHTS / wands);
  for (uint8_t w = 0; w < wands; w++) {
    const RemoteWandView& wand = v.wands[w];
    for (uint8_t k = 0; k < share; k++) {
      Rgb& light = out[w * share + k];
      if (wand.lost) light = (nowMs / RING_BLINK_MS) % 2 == 0 ? red : Rgb{0, 0, 0};
      else if (wand.low && k == 0) light = red;
      else light = dim(paletteColour(wand.colour), level);
    }
  }
}

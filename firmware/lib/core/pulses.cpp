#include "pulses.h"

static const int BAND = 6;

void Pulses::start(Rgb colour, uint32_t nowMs) {
  // Take a free place, or the oldest pulse's.
  Pulse* slot = &pulses_[0];
  for (Pulse& p : pulses_) {
    if (!p.active) {
      slot = &p;
      break;
    }
    if (nowMs - p.startMs > nowMs - slot->startMs) slot = &p;
  }
  *slot = {true, nowMs, colour};
}

bool Pulses::any(uint32_t nowMs) const {
  for (const Pulse& p : pulses_)
    if (p.active && nowMs - p.startMs < PULSE_TRAVEL_MS + PULSE_FLASH_MS) return true;
  return false;
}

void Pulses::render(uint32_t nowMs, Frame& frame, Star& star) {
  for (Pulse& p : pulses_) {
    if (!p.active) continue;
    const uint32_t t = nowMs - p.startMs;
    if (t >= PULSE_TRAVEL_MS + PULSE_FLASH_MS) {
      p.active = false;
      continue;
    }
    if (t < PULSE_TRAVEL_MS) {
      const float head = -1.0f + (float)(ALONG + BAND) * (float)t / PULSE_TRAVEL_MS;
      for (uint8_t along = 0; along < ALONG; along++) {
        const float behind = head - (float)along;
        if (behind < 0 || behind >= BAND) continue;
        const Rgb c = dim(p.colour, (uint8_t)(255.0f * (1.0f - behind / BAND)));
        for (uint8_t around = 0; around < AROUND; around++) frame.at(around, along) = added(frame.at(around, along), c);
      }
    } else {
      // The flash fades out over PULSE_FLASH_MS.
      const uint8_t level = (uint8_t)(255 - 255 * (t - PULSE_TRAVEL_MS) / PULSE_FLASH_MS);
      const Rgb c = dim(p.colour, level);
      for (Rgbw& l : star.led) {
        const Rgb sum = added({l.r, l.g, l.b}, c);
        const uint16_t w = l.w + level / 2;
        l = {sum.r, sum.g, sum.b, (uint8_t)(w > 255 ? 255 : w)};
      }
    }
  }
}

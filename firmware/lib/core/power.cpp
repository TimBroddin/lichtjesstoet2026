#include "power.h"

#include "sizes.h"

static uint32_t idleUa(const PowerModel& m) { return m.idleUaPerLed * (PANEL_LEDS + STAR_LEDS); }

static uint32_t litUa(uint64_t byteSum, const PowerModel& m) { return (uint32_t)(byteSum * m.uaPerChannelFull / 255); }

uint32_t estimateUa(const uint8_t* wire, size_t n, const PowerModel& model) {
  uint64_t sum = 0;
  for (size_t i = 0; i < n; i++) sum += wire[i];
  return idleUa(model) + litUa(sum, model);
}

uint8_t capScale(const uint8_t* wire, size_t n, const PowerModel& model) {
  const uint32_t idle = idleUa(model);
  if (idle >= model.limitUa) return 0;
  uint64_t sum = 0;
  for (size_t i = 0; i < n; i++) sum += wire[i];
  const uint32_t lit = litUa(sum, model);
  if (idle + lit <= model.limitUa) return 255;
  // Scaling rounds every byte down, so this never ends up over the limit.
  return (uint8_t)((uint64_t)(model.limitUa - idle) * 255 / lit);
}

void scaleWire(uint8_t* wire, size_t n, uint8_t scale) {
  if (scale == 255) return;
  for (size_t i = 0; i < n; i++) wire[i] = (uint8_t)((uint16_t)wire[i] * scale / 255);
}

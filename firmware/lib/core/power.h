// Keeps the LEDs inside what the board's 5 V converter can give.
#pragma once
#include <cstddef>
#include <cstdint>

struct PowerModel {
  uint32_t limitUa;           // most the LEDs may draw, in microamps
  uint32_t idleUaPerLed;      // what a dark LED draws
  uint32_t uaPerChannelFull;  // what one colour channel at 255 adds
};

uint32_t estimateUa(const uint8_t* wire, size_t n, const PowerModel& model);
// The largest scale (0..255) that keeps the estimate at or under the limit.
uint8_t capScale(const uint8_t* wire, size_t n, const PowerModel& model);
// Each byte times scale / 255.
void scaleWire(uint8_t* wire, size_t n, uint8_t scale);

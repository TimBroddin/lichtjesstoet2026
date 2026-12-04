// Where a pixel sits in the panel's chain of LEDs.
#pragma once
#include "sizes.h"

struct PanelLayout {
  bool zigzag;         // every second column of 8 runs backwards
  bool reverseAround;  // the first LED is at around 7, not 0
  bool reverseAlong;   // the first LED is at the tip, not the handle
};

uint16_t ledIndex(uint8_t around, uint8_t along, const PanelLayout& layout);

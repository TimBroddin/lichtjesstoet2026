// The bytes that go down the data line: 256 three-byte panel pixels, then
// seven four-byte star pixels.
#pragma once
#include "frame.h"
#include "panel_map.h"

enum class Order3 { GRB, RGB, BRG };
enum class Order4 { GRBW, RGBW };

struct WireFormat {
  PanelLayout layout;
  Order3 panel;
  Order4 star;
};

void encodeWire(const Frame& frame, const Star& star, const WireFormat& format, uint8_t out[WIRE_BYTES]);

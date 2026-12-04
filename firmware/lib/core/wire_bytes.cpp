#include "wire_bytes.h"

void encodeWire(const Frame& frame, const Star& star, const WireFormat& format, uint8_t out[WIRE_BYTES]) {
  for (uint8_t along = 0; along < ALONG; along++)
    for (uint8_t around = 0; around < AROUND; around++) {
      const Rgb c = frame.at(around, along);
      uint8_t* p = out + 3 * ledIndex(around, along, format.layout);
      switch (format.panel) {
        case Order3::GRB: p[0] = c.g; p[1] = c.r; p[2] = c.b; break;
        case Order3::RGB: p[0] = c.r; p[1] = c.g; p[2] = c.b; break;
        case Order3::BRG: p[0] = c.b; p[1] = c.r; p[2] = c.g; break;
      }
    }
  uint8_t* p = out + 3 * PANEL_LEDS;
  for (const Rgbw& c : star.led) {
    if (format.star == Order4::GRBW) {
      p[0] = c.g; p[1] = c.r;
    } else {
      p[0] = c.r; p[1] = c.g;
    }
    p[2] = c.b;
    p[3] = c.w;
    p += 4;
  }
}

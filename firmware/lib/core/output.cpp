#include "output.h"

uint8_t buildWire(const WandOutputs& out, const WireFormat& format, const PowerModel& model, uint8_t* wire,
                  uint8_t* scratch) {
  encodeWire(out.frame, out.star, format, wire);
  const uint8_t cap = capScale(wire, WIRE_BYTES, model);
  scaleWire(wire, WIRE_BYTES, cap);
  if (out.fadeMix < 255) {
    encodeWire(out.fadeFrame, out.fadeStar, format, scratch);
    scaleWire(scratch, WIRE_BYTES, capScale(scratch, WIRE_BYTES, model));
    // Rounded down, so two pictures under the limit mix to one under the limit.
    const uint16_t k = out.fadeMix;
    for (size_t i = 0; i < WIRE_BYTES; i++) wire[i] = (uint8_t)((scratch[i] * (255 - k) + wire[i] * k) / 255);
  }
  scaleWire(wire, WIRE_BYTES, out.brightness);
  return cap;
}

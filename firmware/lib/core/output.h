// Turns what the wand wants to show into the bytes for the LEDs.
#pragma once
#include "power.h"
#include "wand.h"
#include "wire_bytes.h"

// Fills `wire` (WIRE_BYTES long). `scratch` is another WIRE_BYTES of working
// space. The power cap comes first, then a fade's mix, then the light level:
// each picture of a fade is capped by itself, so a full picture and a sparse
// one cross over evenly instead of the cap hiding the fade. Returns the cap's
// scale for the picture being shown (255: not limited), for the report.
uint8_t buildWire(const WandOutputs& out, const WireFormat& format, const PowerModel& model, uint8_t* wire,
                  uint8_t* scratch);

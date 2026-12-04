// Flick pulses: a bright band that runs from the handle to the tip on top of
// whatever the wand is showing, and makes the star flash when it arrives.
#pragma once
#include "frame.h"

constexpr uint32_t PULSE_TRAVEL_MS = 450;  // handle to tip
constexpr uint32_t PULSE_FLASH_MS = 250;   // the star's flash afterwards

class Pulses {
 public:
  void start(Rgb colour, uint32_t nowMs);
  // Adds the running pulses to the frame and the star.
  void render(uint32_t nowMs, Frame& frame, Star& star);
  bool any(uint32_t nowMs) const;

 private:
  struct Pulse {
    bool active = false;
    uint32_t startMs = 0;
    Rgb colour = {0, 0, 0};
  };
  static constexpr int MAX = 4;
  Pulse pulses_[MAX];
};

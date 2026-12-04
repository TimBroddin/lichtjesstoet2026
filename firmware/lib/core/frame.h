// What a wand shows: the 8 x 32 panel and the seven LEDs in the star.
#pragma once
#include "colour.h"
#include "sizes.h"

struct Frame {
  Rgb px[ALONG][AROUND];
  Rgb& at(uint8_t around, uint8_t along) { return px[along][around]; }
  const Rgb& at(uint8_t around, uint8_t along) const { return px[along][around]; }
  void fill(Rgb c) {
    for (auto& row : px)
      for (auto& p : row) p = c;
  }
  // One whole ring.
  void ring(uint8_t along, Rgb c) {
    for (auto& p : px[along]) p = c;
  }
};

struct Star {
  Rgbw led[STAR_LEDS];  // led[0] is the Jewel's centre LED
  void fill(Rgbw c) {
    for (auto& l : led) l = c;
  }
};

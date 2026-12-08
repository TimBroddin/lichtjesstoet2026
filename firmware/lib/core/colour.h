#pragma once
#include <cstdint>

struct Rgb {
  uint8_t r, g, b;
};
struct Rgbw {
  uint8_t r, g, b, w;
};

inline bool operator==(const Rgb& a, const Rgb& b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
inline bool operator!=(const Rgb& a, const Rgb& b) { return !(a == b); }

// hue 0..255 is once round the colour wheel, in six linear sectors.
Rgb hsv(uint8_t hue, uint8_t sat, uint8_t val);
// Each channel times scale / 255.
Rgb dim(Rgb c, uint8_t scale);
// The brighter of the two, per channel.
Rgb lighter(Rgb a, Rgb b);
// a + b per channel, stopping at 255.
Rgb added(Rgb a, Rgb b);
// Between a and b: k = 0 gives a, 255 gives b.
Rgb mix(Rgb a, Rgb b, uint8_t k);
Rgbw mix(Rgbw a, Rgbw b, uint8_t k);

// The colours a girl can pick for her wand.
constexpr uint8_t PALETTE_SIZE = 8;
Rgb paletteColour(uint8_t index);  // index is taken modulo PALETTE_SIZE
// The colour of a wand that has not picked one: from its hardware address.
uint8_t defaultColourIndex(const uint8_t mac[6]);

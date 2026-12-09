#include "colour.h"

Rgb hsv(uint8_t hue, uint8_t sat, uint8_t val) {
  const uint16_t h6 = (uint16_t)hue * 6;
  const uint8_t sector = h6 >> 8;
  const uint16_t f = h6 & 0xFF;
  const uint8_t p = (uint16_t)val * (255 - sat) / 255;
  const uint8_t q = (uint16_t)val * (255 - (uint16_t)sat * f / 255) / 255;
  const uint8_t t = (uint16_t)val * (255 - (uint16_t)sat * (255 - f) / 255) / 255;
  switch (sector) {
    case 0: return {val, t, p};
    case 1: return {q, val, p};
    case 2: return {p, val, t};
    case 3: return {p, q, val};
    case 4: return {t, p, val};
    default: return {val, p, q};
  }
}

Rgb dim(Rgb c, uint8_t scale) {
  return {(uint8_t)((uint16_t)c.r * scale / 255), (uint8_t)((uint16_t)c.g * scale / 255),
          (uint8_t)((uint16_t)c.b * scale / 255)};
}

Rgb lighter(Rgb a, Rgb b) {
  return {a.r > b.r ? a.r : b.r, a.g > b.g ? a.g : b.g, a.b > b.b ? a.b : b.b};
}

static uint8_t sat8(uint16_t v) { return v > 255 ? 255 : (uint8_t)v; }
Rgb added(Rgb a, Rgb b) {
  return {sat8((uint16_t)a.r + b.r), sat8((uint16_t)a.g + b.g), sat8((uint16_t)a.b + b.b)};
}

static uint8_t mix8(uint8_t a, uint8_t b, uint8_t k) { return (uint8_t)(((uint16_t)a * (255 - k) + (uint16_t)b * k + 127) / 255); }
Rgb mix(Rgb a, Rgb b, uint8_t k) { return {mix8(a.r, b.r, k), mix8(a.g, b.g, k), mix8(a.b, b.b, k)}; }
Rgbw mix(Rgbw a, Rgbw b, uint8_t k) { return {mix8(a.r, b.r, k), mix8(a.g, b.g, k), mix8(a.b, b.b, k), mix8(a.w, b.w, k)}; }

// red, orange, yellow, green, cyan, blue, purple, pink
static const uint8_t PALETTE_HUES[PALETTE_SIZE] = {0, 20, 42, 85, 128, 160, 192, 224};

Rgb paletteColour(uint8_t index) { return hsv(PALETTE_HUES[index % PALETTE_SIZE], 255, 255); }

static const char* const PALETTE_NAMES[PALETTE_SIZE] = {"red", "orange", "yellow", "green", "turquoise", "blue", "purple", "pink"};
const char* paletteName(uint8_t index) { return PALETTE_NAMES[index % PALETTE_SIZE]; }

const char* starChoiceName(uint8_t star) {
  if (star == STAR_WHITE) return "white";
  if (star >= 1 && star <= PALETTE_SIZE) return paletteName((uint8_t)(star - 1));
  return "as effect";
}

Rgbw starInColour(Rgbw drawn, uint8_t star) {
  if (star == STAR_AS_EFFECT || star >= STAR_CHOICES) return drawn;
  uint8_t most = drawn.r > drawn.g ? drawn.r : drawn.g;
  if (drawn.b > most) most = drawn.b;
  if (drawn.w > most) most = drawn.w;
  const uint8_t level = (uint8_t)(89 + (uint16_t)most * 166 / 255);  // 35 % .. 100 %
  if (star == STAR_WHITE) return {0, 0, 0, level};
  const Rgb c = dim(paletteColour((uint8_t)(star - 1)), level);
  return {c.r, c.g, c.b, 0};
}

uint8_t defaultColourIndex(const uint8_t mac[6]) { return (uint8_t)((mac[3] + mac[4] + mac[5]) % PALETTE_SIZE); }

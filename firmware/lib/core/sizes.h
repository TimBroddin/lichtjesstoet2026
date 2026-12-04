// The fixed sizes of a wand's lights.
#pragma once
#include <cstddef>
#include <cstdint>

constexpr uint8_t AROUND = 8;  // LEDs around the tube
constexpr uint8_t ALONG = 32;  // LEDs along it; 0 is the handle end
constexpr uint16_t PANEL_LEDS = 256;
constexpr uint8_t STAR_LEDS = 7;  // the Jewel in the star: four bytes each
constexpr size_t WIRE_BYTES = PANEL_LEDS * 3 + STAR_LEDS * 4;  // 796

#include <unity.h>

#include "colour.h"

void setUp() {}
void tearDown() {}

void test_hsv_primaries() {
  Rgb red = hsv(0, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, red.r);
  TEST_ASSERT_EQUAL_UINT8(0, red.g);
  TEST_ASSERT_EQUAL_UINT8(0, red.b);
  Rgb green = hsv(85, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, green.g);
  TEST_ASSERT_TRUE(green.r <= 6);
  TEST_ASSERT_EQUAL_UINT8(0, green.b);
  Rgb blue = hsv(170, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, blue.b);
  TEST_ASSERT_TRUE(blue.g <= 6);
  TEST_ASSERT_EQUAL_UINT8(0, blue.r);
}

void test_hsv_grey_and_black() {
  Rgb grey = hsv(40, 0, 100);
  TEST_ASSERT_EQUAL_UINT8(100, grey.r);
  TEST_ASSERT_EQUAL_UINT8(100, grey.g);
  TEST_ASSERT_EQUAL_UINT8(100, grey.b);
  Rgb black = hsv(40, 255, 0);
  TEST_ASSERT_EQUAL_INT(0, black.r + black.g + black.b);
}

void test_dim() {
  Rgb c = dim({200, 100, 0}, 128);
  TEST_ASSERT_EQUAL_UINT8(100, c.r);
  TEST_ASSERT_EQUAL_UINT8(50, c.g);
  TEST_ASSERT_EQUAL_UINT8(0, c.b);
}

void test_palette_has_eight_different_colours_and_wraps() {
  for (uint8_t i = 0; i < PALETTE_SIZE; i++)
    for (uint8_t j = i + 1; j < PALETTE_SIZE; j++) TEST_ASSERT_TRUE(paletteColour(i) != paletteColour(j));
  TEST_ASSERT_TRUE(paletteColour(8) == paletteColour(0));
}

void test_default_colour_comes_from_the_address() {
  const uint8_t a[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64};
  TEST_ASSERT_EQUAL_UINT8((0x81 + 0xA8 + 0x64) % 8, defaultColourIndex(a));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_hsv_primaries);
  RUN_TEST(test_hsv_grey_and_black);
  RUN_TEST(test_dim);
  RUN_TEST(test_palette_has_eight_different_colours_and_wraps);
  RUN_TEST(test_default_colour_comes_from_the_address);
  return UNITY_END();
}

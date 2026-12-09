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

void test_mix_goes_from_one_colour_to_the_other() {
  const Rgb a = {200, 0, 50}, b = {0, 100, 50};
  TEST_ASSERT_TRUE(mix(a, b, 0) == a);
  TEST_ASSERT_TRUE(mix(a, b, 255) == b);
  const Rgb half = mix(a, b, 128);
  TEST_ASSERT_UINT8_WITHIN(1, 100, half.r);
  TEST_ASSERT_UINT8_WITHIN(1, 50, half.g);
  TEST_ASSERT_EQUAL_UINT8(50, half.b);
  const Rgbw w = mix(Rgbw{0, 0, 0, 0}, Rgbw{10, 20, 30, 200}, 128);
  TEST_ASSERT_UINT8_WITHIN(1, 100, w.w);
  TEST_ASSERT_UINT8_WITHIN(1, 15, w.b);
}

// ---- the star's colour, when the parent chose one ----

void test_a_star_left_to_the_effect_is_not_changed() {
  const Rgbw drawn = {10, 20, 30, 40};
  const Rgbw got = starInColour(drawn, STAR_AS_EFFECT);
  TEST_ASSERT_TRUE(got.r == 10 && got.g == 20 && got.b == 30 && got.w == 40);
  // A choice that does not exist is left to the effect too.
  const Rgbw odd = starInColour(drawn, STAR_CHOICES);
  TEST_ASSERT_TRUE(odd.r == 10 && odd.g == 20 && odd.b == 30 && odd.w == 40);
}

void test_a_chosen_star_colour_follows_the_effects_brightness_but_never_goes_out() {
  const uint8_t green = 4;  // the fourth palette colour
  TEST_ASSERT_TRUE(paletteColour(green - 1).g == 255 && paletteColour(green - 1).r <= 1);
  // Whatever colour the effect drew, the star is green.
  const Rgbw full = starInColour({255, 0, 0, 0}, green);
  TEST_ASSERT_TRUE(full.r <= 1 && full.g == 255 && full.b == 0 && full.w == 0);
  const Rgbw fromWhite = starInColour({0, 0, 0, 255}, green);
  TEST_ASSERT_TRUE(fromWhite.r <= 1 && fromWhite.g == 255 && fromWhite.w == 0);
  // A star the effect left dark still shows the colour, at about a third.
  const Rgbw dark = starInColour({0, 0, 0, 0}, green);
  TEST_ASSERT_UINT8_WITHIN(3, 89, dark.g);
  TEST_ASSERT_TRUE(dark.r == 0 && dark.b == 0 && dark.w == 0);
  // In between it follows the effect.
  const Rgbw half = starInColour({0, 0, 128, 0}, green);
  TEST_ASSERT_UINT8_WITHIN(3, 172, half.g);
  for (int v = 1; v < 256; v++)
    TEST_ASSERT_TRUE(starInColour({(uint8_t)v, 0, 0, 0}, green).g >= starInColour({(uint8_t)(v - 1), 0, 0, 0}, green).g);
}

void test_every_palette_colour_can_be_the_stars() {
  for (uint8_t i = 0; i < PALETTE_SIZE; i++) {
    const Rgbw s = starInColour({255, 255, 255, 255}, (uint8_t)(i + 1));
    const Rgb p = paletteColour(i);
    TEST_ASSERT_TRUE(s.r == p.r && s.g == p.g && s.b == p.b && s.w == 0);
  }
}

void test_a_white_star_uses_the_white_led_only() {
  TEST_ASSERT_EQUAL_UINT8(PALETTE_SIZE + 1, STAR_WHITE);
  const Rgbw full = starInColour({255, 0, 0, 0}, STAR_WHITE);
  TEST_ASSERT_TRUE(full.r == 0 && full.g == 0 && full.b == 0 && full.w == 255);
  const Rgbw dark = starInColour({0, 0, 0, 0}, STAR_WHITE);
  TEST_ASSERT_UINT8_WITHIN(3, 89, dark.w);
  TEST_ASSERT_TRUE(dark.r == 0 && dark.g == 0 && dark.b == 0);
}

void test_the_colours_have_names_for_the_remote() {
  const char* names[8] = {"red", "orange", "yellow", "green", "turquoise", "blue", "purple", "pink"};
  for (uint8_t i = 0; i < 8; i++) {
    TEST_ASSERT_EQUAL_STRING(names[i], paletteName(i));
    TEST_ASSERT_EQUAL_STRING(names[i], starChoiceName((uint8_t)(i + 1)));
  }
  TEST_ASSERT_EQUAL_STRING("red", paletteName(8));  // wraps, as the colours do
  TEST_ASSERT_EQUAL_STRING("as effect", starChoiceName(STAR_AS_EFFECT));
  TEST_ASSERT_EQUAL_STRING("white", starChoiceName(STAR_WHITE));
  TEST_ASSERT_EQUAL_STRING("as effect", starChoiceName(STAR_CHOICES));
  TEST_ASSERT_EQUAL_UINT8(10, STAR_CHOICES);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_hsv_primaries);
  RUN_TEST(test_hsv_grey_and_black);
  RUN_TEST(test_dim);
  RUN_TEST(test_palette_has_eight_different_colours_and_wraps);
  RUN_TEST(test_default_colour_comes_from_the_address);
  RUN_TEST(test_mix_goes_from_one_colour_to_the_other);
  RUN_TEST(test_a_star_left_to_the_effect_is_not_changed);
  RUN_TEST(test_a_chosen_star_colour_follows_the_effects_brightness_but_never_goes_out);
  RUN_TEST(test_every_palette_colour_can_be_the_stars);
  RUN_TEST(test_a_white_star_uses_the_white_led_only);
  RUN_TEST(test_the_colours_have_names_for_the_remote);
  return UNITY_END();
}

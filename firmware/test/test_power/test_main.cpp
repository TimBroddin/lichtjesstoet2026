#include <unity.h>

#include <cstring>

#include "power.h"
#include "sizes.h"

void setUp() {}
void tearDown() {}

static const PowerModel M = {700000, 1000, 16000};
static uint8_t wire[WIRE_BYTES];

void test_dark_frame_costs_only_idle_and_is_not_scaled() {
  memset(wire, 0, sizeof wire);
  TEST_ASSERT_EQUAL_UINT32(263000, estimateUa(wire, WIRE_BYTES, M));
  TEST_ASSERT_EQUAL_UINT8(255, capScale(wire, WIRE_BYTES, M));
}

void test_full_white_is_brought_under_the_limit() {
  memset(wire, 255, sizeof wire);
  TEST_ASSERT_EQUAL_UINT32(263000 + 796u * 16000u, estimateUa(wire, WIRE_BYTES, M));
  uint8_t s = capScale(wire, WIRE_BYTES, M);
  scaleWire(wire, WIRE_BYTES, s);
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, M) <= 700000);
  TEST_ASSERT_TRUE(s >= 7);  // and not darker than needed: 437000 / 12736000 * 255 = 8.7
}

void test_a_frame_under_the_limit_is_left_alone() {
  memset(wire, 0, sizeof wire);
  for (int i = 0; i < 20; i++) wire[i] = 255;  // 20 * 16 mA + 263 mA idle = 583 mA
  TEST_ASSERT_EQUAL_UINT8(255, capScale(wire, WIRE_BYTES, M));
}

void test_cap_holds_after_a_brightness_scale() {
  memset(wire, 255, sizeof wire);
  scaleWire(wire, WIRE_BYTES, 110);
  scaleWire(wire, WIRE_BYTES, capScale(wire, WIRE_BYTES, M));
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, M) <= 700000);
}

void test_limit_below_idle_gives_zero() {
  memset(wire, 255, sizeof wire);
  TEST_ASSERT_EQUAL_UINT8(0, capScale(wire, WIRE_BYTES, {200000, 1000, 16000}));
}

void test_a_mixed_frame_just_over_the_limit_ends_under_it() {
  for (size_t i = 0; i < WIRE_BYTES; i++) wire[i] = (uint8_t)(i * 37 % 256);
  scaleWire(wire, WIRE_BYTES, capScale(wire, WIRE_BYTES, M));
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, M) <= 700000);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_dark_frame_costs_only_idle_and_is_not_scaled);
  RUN_TEST(test_full_white_is_brought_under_the_limit);
  RUN_TEST(test_a_frame_under_the_limit_is_left_alone);
  RUN_TEST(test_cap_holds_after_a_brightness_scale);
  RUN_TEST(test_limit_below_idle_gives_zero);
  RUN_TEST(test_a_mixed_frame_just_over_the_limit_ends_under_it);
  return UNITY_END();
}

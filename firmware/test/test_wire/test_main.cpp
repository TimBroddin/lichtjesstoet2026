#include <unity.h>

#include "wire_bytes.h"

void setUp() {}
void tearDown() {}

static const WireFormat F = {{true, false, false}, Order3::GRB, Order4::GRBW};
static uint8_t out[WIRE_BYTES];

void test_panel_pixels_go_to_their_led_in_wire_order() {
  Frame f;
  f.fill({0, 0, 0});
  Star s;
  s.fill({0, 0, 0, 0});
  f.at(0, 0) = {1, 2, 3};
  f.at(0, 1) = {4, 5, 6};  // LED 15 in zigzag wiring
  encodeWire(f, s, F, out);
  TEST_ASSERT_EQUAL_UINT8(2, out[0]);
  TEST_ASSERT_EQUAL_UINT8(1, out[1]);
  TEST_ASSERT_EQUAL_UINT8(3, out[2]);
  TEST_ASSERT_EQUAL_UINT8(5, out[45]);
  TEST_ASSERT_EQUAL_UINT8(4, out[46]);
  TEST_ASSERT_EQUAL_UINT8(6, out[47]);
}

void test_star_follows_the_panel_with_four_bytes_each() {
  Frame f;
  f.fill({0, 0, 0});
  Star s;
  s.fill({0, 0, 0, 0});
  s.led[0] = {10, 20, 30, 40};
  s.led[6] = {1, 2, 3, 4};
  encodeWire(f, s, F, out);
  const uint8_t first[4] = {20, 10, 30, 40}, last[4] = {2, 1, 3, 4};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(first, out + 768, 4);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(last, out + 792, 4);
}

void test_other_orders() {
  Frame f;
  f.fill({0, 0, 0});
  Star s;
  s.fill({0, 0, 0, 0});
  f.at(0, 0) = {1, 2, 3};
  s.led[0] = {10, 20, 30, 40};
  encodeWire(f, s, {{true, false, false}, Order3::RGB, Order4::RGBW}, out);
  const uint8_t rgb[3] = {1, 2, 3}, rgbw[4] = {10, 20, 30, 40};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(rgb, out, 3);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(rgbw, out + 768, 4);
  encodeWire(f, s, {{true, false, false}, Order3::BRG, Order4::GRBW}, out);
  const uint8_t brg[3] = {3, 1, 2};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(brg, out, 3);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_panel_pixels_go_to_their_led_in_wire_order);
  RUN_TEST(test_star_follows_the_panel_with_four_bytes_each);
  RUN_TEST(test_other_orders);
  return UNITY_END();
}

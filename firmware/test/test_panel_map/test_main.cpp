#include <unity.h>

#include "panel_map.h"

void setUp() {}
void tearDown() {}

static const PanelLayout Z = {true, false, false};

void test_zigzag_runs_up_even_columns_and_down_odd_ones() {
  TEST_ASSERT_EQUAL_UINT16(0, ledIndex(0, 0, Z));
  TEST_ASSERT_EQUAL_UINT16(7, ledIndex(7, 0, Z));
  TEST_ASSERT_EQUAL_UINT16(15, ledIndex(0, 1, Z));
  TEST_ASSERT_EQUAL_UINT16(8, ledIndex(7, 1, Z));
  TEST_ASSERT_EQUAL_UINT16(255, ledIndex(0, 31, Z));
  TEST_ASSERT_EQUAL_UINT16(248, ledIndex(7, 31, Z));
}

void test_straight_wiring() { TEST_ASSERT_EQUAL_UINT16(8, ledIndex(0, 1, {false, false, false})); }

void test_reversals() {
  TEST_ASSERT_EQUAL_UINT16(255, ledIndex(0, 0, {false, true, true}));
  TEST_ASSERT_EQUAL_UINT16(7, ledIndex(0, 0, {true, true, false}));
}

void test_every_layout_uses_each_led_once() {
  for (int flags = 0; flags < 8; flags++) {
    const PanelLayout l = {(flags & 1) != 0, (flags & 2) != 0, (flags & 4) != 0};
    bool seen[PANEL_LEDS] = {};
    for (uint8_t along = 0; along < ALONG; along++)
      for (uint8_t around = 0; around < AROUND; around++) {
        const uint16_t i = ledIndex(around, along, l);
        TEST_ASSERT_TRUE(i < PANEL_LEDS);
        TEST_ASSERT_FALSE(seen[i]);
        seen[i] = true;
      }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_zigzag_runs_up_even_columns_and_down_odd_ones);
  RUN_TEST(test_straight_wiring);
  RUN_TEST(test_reversals);
  RUN_TEST(test_every_layout_uses_each_led_once);
  return UNITY_END();
}

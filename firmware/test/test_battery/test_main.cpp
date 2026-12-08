#include <unity.h>

#include "battery.h"

void setUp() {}
void tearDown() {}

void test_levels_going_down() {
  Battery b;
  TEST_ASSERT_TRUE(b.update(3900) == BatteryLevel::Normal);
  TEST_ASSERT_TRUE(b.update(3400) == BatteryLevel::Normal);
  TEST_ASSERT_TRUE(b.update(3399) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3299) == BatteryLevel::Warn);
  TEST_ASSERT_TRUE(b.update(3200) == BatteryLevel::Dark);
}

void test_hovering_at_a_threshold_does_not_flap() {
  Battery b;
  b.update(3390);
  TEST_ASSERT_TRUE(b.update(3410) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3499) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3500) == BatteryLevel::Normal);
}

void test_warn_recovers_one_step_at_a_time() {
  Battery b;
  b.update(3250);
  TEST_ASSERT_TRUE(b.update(3399) == BatteryLevel::Warn);
  TEST_ASSERT_TRUE(b.update(3400) == BatteryLevel::Dim);
}

void test_dark_stays_dark() {
  Battery b;
  b.update(3100);
  TEST_ASSERT_TRUE(b.update(4100) == BatteryLevel::Dark);
}

void test_an_empty_cell_at_switch_on_is_dark_at_once() {
  Battery b;
  TEST_ASSERT_TRUE(b.update(3150) == BatteryLevel::Dark);
}

// A lithium cell does not empty in a straight line: it sits around 3.7 V for
// most of its charge and then drops fast.
void test_percent_follows_the_cells_curve() {
  const uint16_t mv[7] = {4100, 3950, 3800, 3700, 3600, 3450, 3200};
  const uint8_t pct[7] = {100, 80, 60, 40, 20, 8, 0};
  for (int i = 0; i < 7; i++) TEST_ASSERT_EQUAL_UINT8(pct[i], batteryPercent(mv[i]));
  TEST_ASSERT_EQUAL_UINT8(70, batteryPercent(3875));  // halfway between two points
  TEST_ASSERT_EQUAL_UINT8(30, batteryPercent(3650));
}

void test_percent_stops_at_0_and_100() {
  TEST_ASSERT_EQUAL_UINT8(0, batteryPercent(0));
  TEST_ASSERT_EQUAL_UINT8(0, batteryPercent(3000));
  TEST_ASSERT_EQUAL_UINT8(100, batteryPercent(4200));
  TEST_ASSERT_EQUAL_UINT8(100, batteryPercent(65535));
}

void test_percent_never_rises_when_the_voltage_falls() {
  uint8_t before = 0;
  for (uint16_t mv = 2900; mv <= 4300; mv++) {
    TEST_ASSERT_TRUE(batteryPercent(mv) >= before);
    before = batteryPercent(mv);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_levels_going_down);
  RUN_TEST(test_hovering_at_a_threshold_does_not_flap);
  RUN_TEST(test_warn_recovers_one_step_at_a_time);
  RUN_TEST(test_dark_stays_dark);
  RUN_TEST(test_an_empty_cell_at_switch_on_is_dark_at_once);
  RUN_TEST(test_percent_follows_the_cells_curve);
  RUN_TEST(test_percent_stops_at_0_and_100);
  RUN_TEST(test_percent_never_rises_when_the_voltage_falls);
  return UNITY_END();
}

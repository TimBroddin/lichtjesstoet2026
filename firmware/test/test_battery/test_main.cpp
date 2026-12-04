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

void test_percent() {
  TEST_ASSERT_EQUAL_UINT8(0, batteryPercent(3000));
  TEST_ASSERT_EQUAL_UINT8(0, batteryPercent(3200));
  TEST_ASSERT_EQUAL_UINT8(50, batteryPercent(3650));
  TEST_ASSERT_EQUAL_UINT8(100, batteryPercent(4200));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_levels_going_down);
  RUN_TEST(test_hovering_at_a_threshold_does_not_flap);
  RUN_TEST(test_warn_recovers_one_step_at_a_time);
  RUN_TEST(test_dark_stays_dark);
  RUN_TEST(test_an_empty_cell_at_switch_on_is_dark_at_once);
  RUN_TEST(test_percent);
  return UNITY_END();
}

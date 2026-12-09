#include <unity.h>

#include "knob.h"

void setUp() {}
void tearDown() {}

void test_one_count_per_click_passes_through() {
  Knob k(1);
  TEST_ASSERT_EQUAL_INT(1, k.turn(1));
  TEST_ASSERT_EQUAL_INT(3, k.turn(3));
  TEST_ASSERT_EQUAL_INT(0, k.turn(0));
}

void test_counts_are_kept_until_they_make_a_click() {
  Knob k(2);
  TEST_ASSERT_EQUAL_INT(0, k.turn(1));
  TEST_ASSERT_EQUAL_INT(1, k.turn(1));
  TEST_ASSERT_EQUAL_INT(2, k.turn(5));  // one count is kept
  TEST_ASSERT_EQUAL_INT(1, k.turn(1));
}

void test_the_other_way_is_negative() {
  Knob k(2);
  TEST_ASSERT_EQUAL_INT(-1, k.turn(-2));
  TEST_ASSERT_EQUAL_INT(0, k.turn(-1));
  TEST_ASSERT_EQUAL_INT(-1, k.turn(-1));
}

void test_turning_back_uses_up_the_rest() {
  Knob k(2);
  TEST_ASSERT_EQUAL_INT(0, k.turn(1));
  TEST_ASSERT_EQUAL_INT(0, k.turn(-1));
  TEST_ASSERT_EQUAL_INT(1, k.turn(2));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_one_count_per_click_passes_through);
  RUN_TEST(test_counts_are_kept_until_they_make_a_click);
  RUN_TEST(test_the_other_way_is_negative);
  RUN_TEST(test_turning_back_uses_up_the_rest);
  return UNITY_END();
}

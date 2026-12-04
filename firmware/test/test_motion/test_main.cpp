#include <unity.h>

#include "motion.h"

void setUp() {}
void tearDown() {}

static const ImuSample TIP_UP = {1, 0, 0, 0, 0, 0};
static const ImuSample TIP_DOWN = {-1, 0, 0, 0, 0, 0};

static Motion run(MotionTracker& t, const ImuSample& s, uint32_t ms, int* flicks = nullptr) {
  Motion m = {0, 0, false};
  for (uint32_t i = 0; i < ms; i += 16) {
    m = t.update(s, 16);
    if (flicks && m.flick) (*flicks)++;
  }
  return m;
}

void test_up_follows_gravity_along_the_wand() {
  MotionTracker t;
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 1.0f, run(t, TIP_UP, 1000).up);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, -1.0f, run(t, TIP_DOWN, 1000).up);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 0.0f, run(t, {0, 1, 0, 0, 0, 0}, 1000).up);
}

void test_a_still_wand_is_not_shaking() {
  MotionTracker t;
  TEST_ASSERT_TRUE(run(t, TIP_UP, 1000).shake < 0.05f);
}

void test_shaking_rises_at_once_and_dies_away() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  Motion m = {0, 0, false};
  for (int i = 0; i < 60; i++) m = t.update({i % 6 < 3 ? 2.5f : -2.5f, 0, 0, 0, 0, 0}, 16);
  TEST_ASSERT_TRUE(m.shake > 0.6f);
  TEST_ASSERT_TRUE(run(t, TIP_UP, 300).shake > 0.2f);
  TEST_ASSERT_TRUE(run(t, TIP_UP, 3000).shake < 0.1f);
}

void test_a_flick_counts_once() {
  MotionTracker t;
  int flicks = 0;
  run(t, TIP_UP, 500, &flicks);
  run(t, {1, 0, 0, 0, 600, 0}, 64, &flicks);
  run(t, TIP_UP, 500, &flicks);
  TEST_ASSERT_EQUAL_INT(1, flicks);
}

void test_a_long_spin_is_one_flick() {
  MotionTracker t;
  int flicks = 0;
  run(t, {1, 0, 0, 0, 0, 600}, 2000, &flicks);
  TEST_ASSERT_EQUAL_INT(1, flicks);
}

void test_two_flicks_need_a_gap() {
  MotionTracker t;
  int flicks = 0;
  run(t, {1, 0, 0, 0, 600, 0}, 64, &flicks);
  run(t, TIP_UP, 100, &flicks);
  run(t, {1, 0, 0, 0, 600, 0}, 64, &flicks);  // 164 ms after the first: too soon
  TEST_ASSERT_EQUAL_INT(1, flicks);
  run(t, TIP_UP, 500, &flicks);
  run(t, {1, 0, 0, 0, 600, 0}, 64, &flicks);
  TEST_ASSERT_EQUAL_INT(2, flicks);
}

void test_twisting_about_the_wands_own_axis_is_not_a_flick() {
  MotionTracker t;
  int flicks = 0;
  run(t, {1, 0, 0, 900, 0, 0}, 500, &flicks);
  TEST_ASSERT_EQUAL_INT(0, flicks);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_up_follows_gravity_along_the_wand);
  RUN_TEST(test_a_still_wand_is_not_shaking);
  RUN_TEST(test_shaking_rises_at_once_and_dies_away);
  RUN_TEST(test_a_flick_counts_once);
  RUN_TEST(test_a_long_spin_is_one_flick);
  RUN_TEST(test_two_flicks_need_a_gap);
  RUN_TEST(test_twisting_about_the_wands_own_axis_is_not_a_flick);
  return UNITY_END();
}

#include <unity.h>

#include <cmath>
#include <initializer_list>

#include "config.h"
#include "motion.h"

void setUp() {}
void tearDown() {}

static const ImuSample TIP_UP = {1, 0, 0, 0, 0, 0};
static const ImuSample TIP_DOWN = {-1, 0, 0, 0, 0, 0};
static const ImuSample LEVEL = {0, 1, 0, 0, 0, 0};

static uint32_t clockMs;      // runs on through a test, to time the raises
static uint32_t lastRaiseMs;
static uint32_t closestRaisesMs;

static Motion run(MotionTracker& t, const ImuSample& s, uint32_t ms, int* raises = nullptr) {
  Motion m = {0, 0, 0, false};
  for (uint32_t i = 0; i < ms; i += 16) {
    m = t.update(s, 16);
    clockMs += 16;
    if (m.raise) {
      if (raises) (*raises)++;
      if (lastRaiseMs && clockMs - lastRaiseMs < closestRaisesMs) closestRaisesMs = clockMs - lastRaiseMs;
      lastRaiseMs = clockMs;
    }
  }
  return m;
}
// Turns the wand end over end from `fromDeg` to `toDeg` away from tip-up, the
// way a hand does: gravity and the gyro agree.
static Motion swing(MotionTracker& t, float fromDeg, float toDeg, uint32_t ms, int* raises = nullptr) {
  Motion m = {0, 0, 0, false};
  const int steps = (int)(ms / 16);
  const float rate = (toDeg - fromDeg) / ((float)ms / 1000.0f);
  for (int i = 1; i <= steps; i++) {
    const float a = (fromDeg + (toDeg - fromDeg) * (float)i / (float)steps) * (3.1415927f / 180.0f);
    m = run(t, {cosf(a), sinf(a), 0, 0, 0, rate}, 16, raises);
  }
  return m;
}
static void fresh() {
  clockMs = 0;
  lastRaiseMs = 0;
  closestRaisesMs = 1000000;
}

void test_up_follows_gravity_along_the_wand() {
  MotionTracker t;
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 1.0f, run(t, TIP_UP, 1000).up);
  swing(t, 0, 180, 500);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, -1.0f, run(t, TIP_DOWN, 600).up);
  swing(t, 180, 90, 300);
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 0.0f, run(t, LEVEL, 600).up);
}

// A push of the hand that happens to read 1 g for an instant is not gravity.
void test_a_moment_at_one_g_inside_a_push_is_not_read_as_tilt() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  run(t, {3, 0, 0, 0, 0, 0}, 100);
  TEST_ASSERT_TRUE(run(t, TIP_DOWN, 100).up > 0.9f);
  run(t, {3, 0, 0, 0, 0, 0}, 100);
  TEST_ASSERT_TRUE(run(t, TIP_UP, 300).up > 0.9f);
}

// A real sensor is never at zero when still: the gyro reads some degrees per
// second and gravity is not exactly 1 g. The wand learns that within a minute,
// and until then it is never worse than the sensor's own error.
void test_a_still_wand_ends_with_no_movement_and_no_twist() {
  MotionTracker t;
  const ImuSample still = {1.05f, 0, 0, 15, -12, 9};
  for (int i = 0; i < 62 * 5; i++) {
    const Motion m = t.update(still, 16);
    TEST_ASSERT_TRUE(fabsf(m.twist) <= 15.0f);
    TEST_ASSERT_TRUE(m.movement <= 0.25f);
  }
  const Motion m = run(t, still, 90000);
  TEST_ASSERT_TRUE(m.movement < 0.05f);
  TEST_ASSERT_TRUE(fabsf(m.twist) < 2.0f);
}

// Waking by the button is a restart in a moving hand.
void test_a_wand_switched_on_while_moving_does_not_take_that_for_still() {
  MotionTracker t;
  run(t, {1.5f, 0, 0, 300, 80, 0}, 300);
  const Motion m = run(t, TIP_UP, 1500);
  TEST_ASSERT_TRUE(fabsf(m.twist) < 2.0f);
  TEST_ASSERT_TRUE(m.movement < 0.1f);
}

// However long the wand is spun one way, it does not turn back by itself after.
void test_a_long_spin_leaves_almost_no_twist_behind() {
  MotionTracker t;
  run(t, {1, 0, 0, 600, 0, 0}, 20000);
  TEST_ASSERT_TRUE(fabsf(run(t, TIP_UP, 500).twist) <= REST_GYRO_MAX_DPS);
  TEST_ASSERT_TRUE(fabsf(run(t, TIP_UP, 60000).twist) < 2.0f);
}

void test_a_slow_twist_is_not_undone_afterwards() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  TEST_ASSERT_TRUE(run(t, {1, 0, 0, 25, 0, 0}, 2000).twist > 20.0f);
  TEST_ASSERT_TRUE(fabsf(run(t, TIP_UP, 500).twist) < 3.0f);
}

void test_twisting_fast_counts_no_more_than_a_calm_twist() {
  MotionTracker t;
  for (int i = 0; i < 125; i++) TEST_ASSERT_TRUE(fabsf(t.update({1, 0, 0, i % 60 < 30 ? 900.0f : -900.0f, 0, 0}, 16).twist) <= TWIST_MAX_DPS);
  TEST_ASSERT_FLOAT_WITHIN(5.0f, TWIST_MAX_DPS, run(t, {1, 0, 0, 900, 0, 0}, 1000).twist);
}

void test_calm_movement_is_already_full() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  TEST_ASSERT_TRUE(run(t, {1, 0, 0, 0, 120, 0}, 300).movement > 0.9f);
  MotionTracker u;
  run(u, TIP_UP, 500);
  TEST_ASSERT_TRUE(run(u, {1.3f, 0, 0, 0, 0, 0}, 300).movement > 0.9f);
}

void test_movement_never_exceeds_one() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  for (int i = 0; i < 62; i++) TEST_ASSERT_TRUE(t.update({3, 2, 2, 900, 900, 900}, 16).movement <= 1.0f);
}

void test_movement_dies_away() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  run(t, {1, 0, 0, 0, 200, 0}, 300);
  TEST_ASSERT_TRUE(run(t, TIP_UP, 300).movement > 0.2f);
  TEST_ASSERT_TRUE(run(t, TIP_UP, 3000).movement < 0.1f);
}

void test_twist_is_the_turn_about_the_long_axis() {
  MotionTracker t;
  run(t, TIP_UP, 500);
  const float along = run(t, {1, 0, 0, 60, 0, 0}, 500).twist;
  TEST_ASSERT_TRUE(along > 50 && along < 62);
  MotionTracker u;
  run(u, TIP_UP, 500);
  TEST_ASSERT_TRUE(fabsf(run(u, {1, 0, 0, 0, 90, 0}, 500).twist) < 5.0f);
}

void test_raising_from_below_level_counts_once() {
  fresh();
  MotionTracker t;
  int raises = 0;
  run(t, TIP_UP, 500, &raises);
  swing(t, 0, 180, 400, &raises);
  run(t, TIP_DOWN, 400, &raises);
  swing(t, 180, 0, 400, &raises);
  run(t, TIP_UP, 1000, &raises);
  TEST_ASSERT_EQUAL_INT(1, raises);
  run(t, TIP_UP, 3000, &raises);
  TEST_ASSERT_EQUAL_INT(1, raises);
}

void test_raising_from_level_is_not_a_raise() {
  fresh();
  MotionTracker t;
  int raises = 0;
  run(t, TIP_UP, 500, &raises);
  swing(t, 0, 90, 300, &raises);
  run(t, LEVEL, 500, &raises);
  swing(t, 90, 0, 300, &raises);
  run(t, TIP_UP, 1000, &raises);
  TEST_ASSERT_EQUAL_INT(0, raises);
}

// Swinging the wand down and up again and again gains nothing.
void test_raises_are_spaced() {
  fresh();
  MotionTracker t;
  int raises = 0;
  run(t, TIP_UP, 500, &raises);
  for (int i = 0; i < 10; i++) {  // 1.2 s each: ten full swings in 12 s
    swing(t, 0, 180, 300, &raises);
    run(t, TIP_DOWN, 300, &raises);
    swing(t, 180, 0, 300, &raises);
    run(t, TIP_UP, 300, &raises);
  }
  TEST_ASSERT_TRUE(raises >= 3 && raises <= 5);  // not ten
  TEST_ASSERT_TRUE(closestRaisesMs >= RAISE_GAP_MS);
}

// Pumping the wand along its length, tip up, is not tilting: the pull of the
// hand is not gravity.
void test_pumping_the_wand_is_not_a_raise() {
  for (float hz : {1.0f, 1.5f, 2.5f, 4.0f})
    for (float pull : {1.0f, 1.5f, 2.0f, 3.0f})
      for (float wristDps : {0.0f, 40.0f}) {  // a hand also wobbles a little
        fresh();
        MotionTracker t;
        int raises = 0;
        float lowest = 1;
        run(t, TIP_UP, 500, &raises);
        for (int i = 0; i < 625; i++) {  // 10 s
          const float wave = sinf(6.2831853f * hz * (float)i * 0.016f);
          const Motion m = run(t, {1.0f + pull * wave, 0, 0, 0, wristDps * wave, 0}, 16, &raises);
          if (m.up < lowest) lowest = m.up;
        }
        TEST_ASSERT_EQUAL_INT(0, raises);
        TEST_ASSERT_TRUE(lowest > 0.5f);  // nor does it look tipped over to liquid light and snow
      }
}

// A dip below level too short to be meant does not arm a raise.
void test_a_brief_dip_is_not_a_raise() {
  fresh();
  MotionTracker t;
  int raises = 0;
  run(t, TIP_UP, 500, &raises);
  swing(t, 0, 180, 150, &raises);
  swing(t, 180, 0, 150, &raises);
  run(t, TIP_UP, 1000, &raises);
  TEST_ASSERT_EQUAL_INT(0, raises);
}

void test_speed_does_not_matter_for_a_raise() {
  fresh();
  MotionTracker t;
  int raises = 0;
  run(t, TIP_UP, 500, &raises);
  swing(t, 0, 180, 3000, &raises);
  run(t, TIP_DOWN, 500, &raises);
  swing(t, 180, 0, 3000, &raises);
  run(t, TIP_UP, 500, &raises);
  TEST_ASSERT_EQUAL_INT(1, raises);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_up_follows_gravity_along_the_wand);
  RUN_TEST(test_a_moment_at_one_g_inside_a_push_is_not_read_as_tilt);
  RUN_TEST(test_a_still_wand_ends_with_no_movement_and_no_twist);
  RUN_TEST(test_a_wand_switched_on_while_moving_does_not_take_that_for_still);
  RUN_TEST(test_a_long_spin_leaves_almost_no_twist_behind);
  RUN_TEST(test_a_slow_twist_is_not_undone_afterwards);
  RUN_TEST(test_twisting_fast_counts_no_more_than_a_calm_twist);
  RUN_TEST(test_calm_movement_is_already_full);
  RUN_TEST(test_movement_never_exceeds_one);
  RUN_TEST(test_movement_dies_away);
  RUN_TEST(test_twist_is_the_turn_about_the_long_axis);
  RUN_TEST(test_raising_from_below_level_counts_once);
  RUN_TEST(test_raising_from_level_is_not_a_raise);
  RUN_TEST(test_raises_are_spaced);
  RUN_TEST(test_pumping_the_wand_is_not_a_raise);
  RUN_TEST(test_a_brief_dip_is_not_a_raise);
  RUN_TEST(test_speed_does_not_matter_for_a_raise);
  return UNITY_END();
}

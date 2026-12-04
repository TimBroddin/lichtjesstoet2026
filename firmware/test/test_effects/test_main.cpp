#include <unity.h>

#include <cstdlib>
#include <initializer_list>
#include <cstring>

#include "effects/effect.h"

void setUp() {}
void tearDown() {}

static const Rgb RED = {255, 0, 0};

static EffectInput at(uint32_t timeMs, Motion m = NO_SENSOR_MOTION, uint8_t count = 1, uint8_t index = 0) {
  return {timeMs, 16, m, RED, count, index};
}
static Frame once(const Effect& e, const EffectInput& in) {
  Frame f;
  e.reset(1);
  e.render(in, f);
  return f;
}
// Resets, then renders a frame every 16 ms for `ms`, starting at clock `fromMs`.
static Frame runFor(const Effect& e, uint32_t ms, Motion m, uint32_t fromMs = 0, bool reset = true) {
  Frame f;
  if (reset) e.reset(1);
  for (uint32_t t = 16; t <= ms; t += 16) e.render(at(fromMs + t, m), f);
  return f;
}
static uint32_t rowLight(const Frame& f, uint8_t along) {
  uint32_t s = 0;
  for (uint8_t a = 0; a < AROUND; a++) s += f.at(a, along).r + f.at(a, along).g + f.at(a, along).b;
  return s;
}
static uint32_t rowsLight(const Frame& f, uint8_t from, uint8_t to) {
  uint32_t s = 0;
  for (uint8_t y = from; y <= to; y++) s += rowLight(f, y);
  return s;
}
static uint32_t light(const Frame& f) { return rowsLight(f, 0, ALONG - 1); }
static bool same(const Frame& a, const Frame& b, int tolerance = 0) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = a.at(x, y), q = b.at(x, y);
      if (abs(p.r - q.r) > tolerance || abs(p.g - q.g) > tolerance || abs(p.b - q.b) > tolerance) return false;
    }
  return true;
}
static uint8_t brightestRow(const Frame& f) {
  uint8_t best = 0;
  for (uint8_t y = 1; y < ALONG; y++)
    if (rowLight(f, y) > rowLight(f, best)) best = y;
  return best;
}

// ---- rainbow spiral ----

void test_rainbow_is_the_same_on_two_wands_at_the_same_time() {
  TEST_ASSERT_TRUE(same(once(RAINBOW_SPIRAL, at(5000)), once(RAINBOW_SPIRAL, at(5000))));
}

void test_rainbow_winds_around_the_tube() {
  const Frame f = once(RAINBOW_SPIRAL, at(0));
  for (uint8_t i = 0; i < AROUND; i++)
    for (uint8_t j = i + 1; j < AROUND; j++) TEST_ASSERT_TRUE(f.at(i, 0) != f.at(j, 0));
  TEST_ASSERT_TRUE(f.at(0, 4) == f.at(1, 0));  // 4 along x 8 == 1 around x 32
}

void test_rainbow_moves_and_comes_round_in_four_seconds() {
  TEST_ASSERT_FALSE(same(once(RAINBOW_SPIRAL, at(0)), once(RAINBOW_SPIRAL, at(500))));
  TEST_ASSERT_TRUE(same(once(RAINBOW_SPIRAL, at(0)), once(RAINBOW_SPIRAL, at(4000))));
}

void test_rainbow_runs_backwards_tip_down() {
  // 100 frames tip down from clock 4000 to 5600 end where a fresh run was at 2400.
  const Frame f = runFor(RAINBOW_SPIRAL, 1600, {-1.0f, 0, false}, 4000);
  TEST_ASSERT_TRUE(same(f, once(RAINBOW_SPIRAL, at(2400)), 8));
}

void test_rainbow_stands_still_when_level() {
  RAINBOW_SPIRAL.reset(1);
  Frame a, b;
  RAINBOW_SPIRAL.render(at(1000, {0, 0, false}), a);
  for (uint32_t t = 1016; t <= 2000; t += 16) RAINBOW_SPIRAL.render(at(t, {0, 0, false}), b);
  TEST_ASSERT_TRUE(same(a, b, 8));
}

// ---- pass it on ----

void test_pass_it_on_alone_loops_every_two_seconds() {
  const Frame a = once(PASS_IT_ON, at(300)), b = once(PASS_IT_ON, at(2300));
  for (uint8_t y = 0; y < ALONG; y++) TEST_ASSERT_EQUAL(rowLight(a, y) > 200, rowLight(b, y) > 200);
  TEST_ASSERT_TRUE(brightestRow(once(PASS_IT_ON, at(1000))) > brightestRow(once(PASS_IT_ON, at(500))));
}

static bool hasBand(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    if (f.at(0, y).r > 100 || f.at(0, y).g > 100 || f.at(0, y).b > 100) return true;
  return false;
}
static bool allFaint(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (f.at(x, y).r >= 40 || f.at(x, y).g >= 40 || f.at(x, y).b >= 40) return false;
  return true;
}

void test_pass_it_on_takes_turns() {
  TEST_ASSERT_TRUE(hasBand(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 0))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 1))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 2))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(3000, NO_SENSOR_MOTION, 3, 0))));
  TEST_ASSERT_TRUE(hasBand(once(PASS_IT_ON, at(3000, NO_SENSOR_MOTION, 3, 1))));
}

void test_pass_it_on_rests_in_its_own_colour() {
  const Frame f = once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 2));
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) TEST_ASSERT_TRUE(f.at(x, y) == (Rgb{15, 0, 0}));
}

// ---- fire ----

void test_fire_burns_at_the_low_end_and_rises() {
  const Frame up = runFor(FIRE, 3000, {1.0f, 0, false});
  TEST_ASSERT_TRUE(rowsLight(up, 0, 7) > 0);
  TEST_ASSERT_TRUE(rowsLight(up, 0, 7) > rowsLight(up, 24, 31));
  const Frame down = runFor(FIRE, 3000, {-1.0f, 0, false});
  TEST_ASSERT_TRUE(rowsLight(down, 24, 31) > rowsLight(down, 0, 7));
}

void test_fire_is_warm() {
  const Frame f = runFor(FIRE, 3000, {1.0f, 0, false});
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      TEST_ASSERT_TRUE(f.at(x, y).r >= f.at(x, y).g);
      TEST_ASSERT_TRUE(f.at(x, y).g >= f.at(x, y).b);
    }
}

// ---- liquid light ----

void test_liquid_pools_at_the_low_end() {
  const Frame up = runFor(LIQUID_LIGHT, 3000, {1.0f, 0, false});
  for (uint8_t y = 0; y <= 10; y++) TEST_ASSERT_TRUE(rowLight(up, y) > 0);
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(up, 20, 31));
  const Frame down = runFor(LIQUID_LIGHT, 3000, {-1.0f, 0, false});
  for (uint8_t y = 21; y <= 31; y++) TEST_ASSERT_TRUE(rowLight(down, y) > 0);
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(down, 0, 11));
}

void test_liquid_sloshes_when_tipped() {
  const Frame rest = runFor(LIQUID_LIGHT, 3000, {1.0f, 0, false});
  uint32_t most = 0;
  Frame f;
  for (uint32_t t = 3016; t <= 4000; t += 16) {
    LIQUID_LIGHT.render(at(t, {-1.0f, 0, false}), f);
    if (rowsLight(f, 12, 19) > most) most = rowsLight(f, 12, 19);
  }
  TEST_ASSERT_TRUE(most > rowsLight(rest, 12, 19));
}

// ---- sparkle ----

void test_sparkle_is_calm_when_still_and_full_when_shaken() {
  uint64_t still = 0, shaken = 0;
  Frame f;
  SPARKLE.reset(1);
  for (uint32_t t = 16; t <= 3000; t += 16) {
    SPARKLE.render(at(t, {1.0f, 0, false}), f);
    still += light(f);
    int black = 0;
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 0; x < AROUND; x++)
        if (f.at(x, y) == (Rgb{0, 0, 0})) black++;
    TEST_ASSERT_TRUE(black >= 240);
  }
  SPARKLE.reset(1);
  for (uint32_t t = 16; t <= 3000; t += 16) {
    SPARKLE.render(at(t, {1.0f, 1.0f, false}), f);
    shaken += light(f);
  }
  TEST_ASSERT_TRUE(still > 0);
  TEST_ASSERT_TRUE(shaken > 10 * still);
}

void test_sparkle_uses_the_own_colour() {
  Frame f;
  SPARKLE.reset(1);
  for (uint32_t t = 16; t <= 2000; t += 16) {
    EffectInput in = at(t, {1.0f, 1.0f, false});
    in.ownColour = {0, 0, 255};
    SPARKLE.render(in, f);
  }
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = f.at(x, y);
      TEST_ASSERT_TRUE((p.r == 0 && p.g == 0) || (p.r == p.g && p.g == p.b));
    }
}

// ---- all of them ----

void test_the_table_is_in_the_spec_order() {
  TEST_ASSERT_EQUAL_UINT8(5, EFFECT_COUNT);
  const char* names[5] = {"rainbow spiral", "fire", "liquid light", "sparkle", "pass it on"};
  for (int i = 0; i < 5; i++) {
    TEST_ASSERT_EQUAL_STRING(names[i], EFFECTS[i]->name);
    TEST_ASSERT_EQUAL_STRING(EFFECTS[i]->shortName, effectShortName(i));
  }
}

void test_a_long_gap_between_frames_is_survived() {
  for (uint8_t i = 0; i < EFFECT_COUNT; i++) {
    const Effect& e = *EFFECTS[i];
    Frame f = runFor(e, 1000, NO_SENSOR_MOTION);
    EffectInput late = at(6000);
    late.dtMs = 5000;
    e.render(late, f);
    f = runFor(e, 1000, NO_SENSOR_MOTION, 6000, false);
    TEST_ASSERT_TRUE(light(f) < 255u * 3 * PANEL_LEDS);
  }
}

void test_no_effect_flashes_faster_than_three_times_a_second() {
  static uint32_t lights[1250];
  for (uint8_t i = 0; i < EFFECT_COUNT; i++)
    for (float shake : {0.4f, 1.0f}) {
      const Effect& e = *EFFECTS[i];
      e.reset(7);
      Frame f;
      uint32_t peak = 0;
      for (int n = 0; n < 1250; n++) {  // 20 s
        e.render(at(16 * (n + 1), {1.0f, shake, false}), f);
        lights[n] = light(f);
        if (lights[n] > peak) peak = lights[n];
      }
      // A flash: the light rising from under 30 % of the peak to over 70 %.
      static uint16_t flashAt[1250];
      int flashes = 0;
      bool low = true;
      for (int n = 0; n < 1250; n++) {
        if (lights[n] < 0.3 * peak) low = true;
        if (low && lights[n] > 0.7 * peak) {
          low = false;
          flashAt[flashes++] = (uint16_t)n;
        }
      }
      for (int k = 3; k < flashes; k++) {
        // four flashes inside one second (62 frames) would be too fast
        TEST_ASSERT_TRUE_MESSAGE(flashAt[k] - flashAt[k - 3] > 62, e.name);
      }
    }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_rainbow_is_the_same_on_two_wands_at_the_same_time);
  RUN_TEST(test_rainbow_winds_around_the_tube);
  RUN_TEST(test_rainbow_moves_and_comes_round_in_four_seconds);
  RUN_TEST(test_rainbow_runs_backwards_tip_down);
  RUN_TEST(test_rainbow_stands_still_when_level);
  RUN_TEST(test_pass_it_on_alone_loops_every_two_seconds);
  RUN_TEST(test_pass_it_on_takes_turns);
  RUN_TEST(test_pass_it_on_rests_in_its_own_colour);
  RUN_TEST(test_fire_burns_at_the_low_end_and_rises);
  RUN_TEST(test_fire_is_warm);
  RUN_TEST(test_liquid_pools_at_the_low_end);
  RUN_TEST(test_liquid_sloshes_when_tipped);
  RUN_TEST(test_sparkle_is_calm_when_still_and_full_when_shaken);
  RUN_TEST(test_sparkle_uses_the_own_colour);
  RUN_TEST(test_the_table_is_in_the_spec_order);
  RUN_TEST(test_a_long_gap_between_frames_is_survived);
  RUN_TEST(test_no_effect_flashes_faster_than_three_times_a_second);
  return UNITY_END();
}

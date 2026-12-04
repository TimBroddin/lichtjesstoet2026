#include <unity.h>

#include "pulses.h"

void setUp() {}
void tearDown() {}

static const Rgb GREEN = {0, 255, 0};

static int brightestRow(const Frame& f) {
  int best = -1;
  for (uint8_t y = 0; y < ALONG; y++)
    if (f.at(0, y).g > (best < 0 ? 0 : f.at(0, best).g)) best = y;
  return best;
}

void test_a_pulse_runs_from_handle_to_tip() {
  Pulses p;
  p.start(GREEN, 1000);
  Frame f;
  Star s;
  int last = -1;
  for (uint32_t t = 1000; t < 1000 + PULSE_TRAVEL_MS; t += 30) {
    f.fill({0, 0, 0});
    s.fill({0, 0, 0, 0});
    p.render(t, f, s);
    const int row = brightestRow(f);
    TEST_ASSERT_TRUE(row >= last);
    if (row >= 0) last = row;
  }
  TEST_ASSERT_TRUE(last >= 28);
}

void test_it_is_added_on_top_of_the_effect() {
  Pulses p;
  p.start(GREEN, 0);
  Frame f;
  f.fill({100, 0, 50});
  Star s;
  s.fill({0, 0, 0, 0});
  p.render(200, f, s);
  const int row = brightestRow(f);
  TEST_ASSERT_TRUE(row >= 0);
  TEST_ASSERT_EQUAL_UINT8(100, f.at(3, row).r);
  TEST_ASSERT_EQUAL_UINT8(50, f.at(3, row).b);
  TEST_ASSERT_TRUE(f.at(3, row).g > 100);
}

void test_the_star_flashes_when_it_arrives_and_then_it_is_over() {
  Pulses p;
  p.start(GREEN, 0);
  Frame f;
  Star s;
  f.fill({0, 0, 0});
  s.fill({0, 0, 0, 0});
  p.render(100, f, s);
  TEST_ASSERT_EQUAL_UINT8(0, s.led[0].g);
  p.render(PULSE_TRAVEL_MS + 10, f, s);
  TEST_ASSERT_TRUE(s.led[0].g > 200);
  TEST_ASSERT_TRUE(s.led[6].g > 200);
  TEST_ASSERT_TRUE(p.any(PULSE_TRAVEL_MS + 10));
  f.fill({0, 0, 0});
  s.fill({0, 0, 0, 0});
  p.render(PULSE_TRAVEL_MS + PULSE_FLASH_MS + 1, f, s);
  TEST_ASSERT_EQUAL_UINT8(0, s.led[0].g);
  TEST_ASSERT_EQUAL_INT(-1, brightestRow(f));
  TEST_ASSERT_FALSE(p.any(PULSE_TRAVEL_MS + PULSE_FLASH_MS + 1));
}

void test_many_pulses_at_once_do_not_break_anything() {
  Pulses p;
  for (int i = 0; i < 10; i++) p.start(GREEN, i * 20);
  Frame f;
  Star s;
  f.fill({0, 0, 0});
  s.fill({0, 0, 0, 0});
  p.render(250, f, s);
  TEST_ASSERT_TRUE(brightestRow(f) >= 0);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_a_pulse_runs_from_handle_to_tip);
  RUN_TEST(test_it_is_added_on_top_of_the_effect);
  RUN_TEST(test_the_star_flashes_when_it_arrives_and_then_it_is_over);
  RUN_TEST(test_many_pulses_at_once_do_not_break_anything);
  return UNITY_END();
}

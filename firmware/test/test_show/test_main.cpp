#include <unity.h>

#include <initializer_list>

#include "config.h"
#include "show.h"

void setUp() {}
void tearDown() {}

static Frame frame;
static Star star;

// The effect under the show: the same colour everywhere.
static void effect() {
  frame.fill({200, 100, 40});
  star.fill({80, 40, 20, 60});
}
static void at(uint32_t tMs, uint8_t index, uint8_t count) {
  effect();
  renderShow(tMs, index, count, frame, star);
}
static uint32_t light() {
  uint32_t s = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) s += frame.at(x, y).r + frame.at(x, y).g + frame.at(x, y).b;
  return s;
}
static int lit() {
  int n = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (frame.at(x, y) != (Rgb{0, 0, 0})) n++;
  return n;
}
static int brightestRow() {
  int best = 0;
  for (int y = 1; y < ALONG; y++)
    if (frame.at(0, (uint8_t)y).r > frame.at(0, (uint8_t)best).r) best = y;
  return best;
}

void test_the_effect_fades_out_in_the_first_second() {
  at(0, 0, 3);
  TEST_ASSERT_TRUE(frame.at(2, 2) == (Rgb{200, 100, 40}));
  at(500, 0, 3);
  TEST_ASSERT_UINT8_WITHIN(4, 100, frame.at(2, 2).r);
  TEST_ASSERT_UINT8_WITHIN(3, 30, star.led[0].w);
  at(990, 0, 3);
  TEST_ASSERT_TRUE(frame.at(2, 2).r < 5);
}

void test_the_wave_goes_from_wand_to_wand_in_order() {
  for (uint8_t count : {1, 2, 3, 4})
    for (uint32_t turn = 0; turn < 10; turn++)
      for (uint8_t index = 0; index < count; index++) {
        at(1000 + turn * SHOW_TURN_MS + SHOW_TURN_MS / 2, index, count);  // the middle of a turn
        if (turn % count == index) TEST_ASSERT_TRUE(light() > 0);
        else TEST_ASSERT_EQUAL_UINT32(0, light());
      }
}

void test_the_band_climbs_from_handle_to_tip() {
  at(1000 + 150, 0, 1);
  const int low = brightestRow();
  at(1000 + 300, 0, 1);
  const int mid = brightestRow();
  at(1000 + 450, 0, 1);
  const int high = brightestRow();
  TEST_ASSERT_TRUE(low < mid && mid < high);
  for (uint8_t x = 1; x < AROUND; x++) TEST_ASSERT_TRUE(frame.at(x, (uint8_t)high) == frame.at(0, (uint8_t)high));  // whole rings
  TEST_ASSERT_TRUE(frame.at(0, (uint8_t)high).r > 200 && frame.at(0, (uint8_t)high).b < 100);  // white-gold
}

// Whatever a wand thinks its place and the number of wands are.
void test_the_burst_is_on_every_wand_at_the_same_second() {
  for (uint8_t count : {0, 1, 3, 7})
    for (uint8_t index : {0, 2, 9}) {
      at(7500, index, count);
      TEST_ASSERT_TRUE(lit() >= 40);
      TEST_ASSERT_EQUAL_UINT8(255, star.led[0].w);
      for (uint8_t y = 0; y < ALONG; y++)
        for (uint8_t x = 0; x < AROUND; x++) {
          const Rgb p = frame.at(x, y);
          TEST_ASSERT_TRUE(p.r >= p.g && p.g >= p.b);  // gold or white, never the effect's colour mix
        }
      at(6990, index, count);
      const uint32_t before = light();
      at(7500, index, count);
      TEST_ASSERT_TRUE(light() > before);
    }
}

void test_the_effect_fades_back_in_the_last_second() {
  at(9500, 1, 3);
  TEST_ASSERT_UINT8_WITHIN(4, 100, frame.at(2, 2).r);
  TEST_ASSERT_UINT8_WITHIN(2, 50, frame.at(2, 2).g);
  at(SHOW_MS, 1, 3);
  TEST_ASSERT_TRUE(frame.at(2, 2) == (Rgb{200, 100, 40}));
  TEST_ASSERT_EQUAL_UINT8(60, star.led[0].w);
  at(SHOW_MS + 5000, 1, 3);
  TEST_ASSERT_TRUE(frame.at(2, 2) == (Rgb{200, 100, 40}));
}

void test_the_show_never_flashes_faster_than_three_times_a_second() {
  for (uint8_t count : {1, 3}) {
    static uint32_t lights[640];
    uint32_t peak = 0;
    for (int n = 0; n < 640; n++) {
      at((uint32_t)n * 16, 0, count);
      lights[n] = light();
      if (lights[n] > peak) peak = lights[n];
    }
    int flashes = 0, flashAt[64];
    bool low = true;
    for (int n = 0; n < 640; n++) {
      if (lights[n] < 0.3 * peak) low = true;
      if (low && lights[n] > 0.7 * peak && flashes < 64) {
        low = false;
        flashAt[flashes++] = n;
      }
    }
    for (int k = 3; k < flashes; k++) TEST_ASSERT_TRUE(flashAt[k] - flashAt[k - 3] > 62);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_the_effect_fades_out_in_the_first_second);
  RUN_TEST(test_the_wave_goes_from_wand_to_wand_in_order);
  RUN_TEST(test_the_band_climbs_from_handle_to_tip);
  RUN_TEST(test_the_burst_is_on_every_wand_at_the_same_second);
  RUN_TEST(test_the_effect_fades_back_in_the_last_second);
  RUN_TEST(test_the_show_never_flashes_faster_than_three_times_a_second);
  return UNITY_END();
}

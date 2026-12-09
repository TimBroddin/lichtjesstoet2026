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

// A flash is a light going from under 30 % of its peak to over 70 %. More than
// three of them in any second is too fast.
static bool tooFast(const float* v, int n) {
  float peak = 0;
  for (int i = 0; i < n; i++)
    if (v[i] > peak) peak = v[i];
  if (peak <= 0) return false;
  int flashes = 0, flashAt[128];
  bool low = true;
  for (int i = 0; i < n; i++) {
    if (v[i] < 0.3f * peak) low = true;
    if (low && v[i] > 0.7f * peak && flashes < 128) {
      low = false;
      flashAt[flashes++] = i;
    }
  }
  for (int k = 3; k < flashes; k++)
    if ((flashAt[k] - flashAt[k - 3]) * 16 <= 1000) return true;
  return false;
}

// Looked at per part of the show (the wave is far dimmer than the burst), and
// for the whole panel, the star and every LED by itself.
void test_the_show_never_flashes_faster_than_three_times_a_second() {
  static float series[AROUND * ALONG + 2][400];
  const uint32_t parts[2][2] = {{1000, 7000}, {7000, 9000}};
  for (uint8_t count : {1, 3})
    for (auto& part : parts) {
      const int n = (int)((part[1] - part[0]) / 16);
      for (int i = 0; i < n; i++) {
        at(part[0] + (uint32_t)i * 16, 0, count);
        series[0][i] = (float)light();
        series[1][i] = (float)(star.led[0].r + star.led[0].g + star.led[0].b + star.led[0].w);
        for (uint8_t y = 0; y < ALONG; y++)
          for (uint8_t x = 0; x < AROUND; x++) {
            const Rgb p = frame.at(x, y);
            series[2 + y * AROUND + x][i] = (float)(p.r + p.g + p.b);
          }
      }
      for (auto& one : series) TEST_ASSERT_FALSE(tooFast(one, n));
    }
}

void test_the_flash_test_itself_sees_a_fast_flash() {
  static float v[400];
  for (int i = 0; i < 400; i++) v[i] = (i / 8) % 2 ? 100.0f : 0.0f;  // on and off every 128 ms
  TEST_ASSERT_TRUE(tooFast(v, 400));
  for (int i = 0; i < 400; i++) v[i] = (i / 16) % 2 ? 100.0f : 0.0f;  // twice a second
  TEST_ASSERT_FALSE(tooFast(v, 400));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_the_effect_fades_out_in_the_first_second);
  RUN_TEST(test_the_wave_goes_from_wand_to_wand_in_order);
  RUN_TEST(test_the_band_climbs_from_handle_to_tip);
  RUN_TEST(test_the_burst_is_on_every_wand_at_the_same_second);
  RUN_TEST(test_the_effect_fades_back_in_the_last_second);
  RUN_TEST(test_the_show_never_flashes_faster_than_three_times_a_second);
  RUN_TEST(test_the_flash_test_itself_sees_a_fast_flash);
  return UNITY_END();
}

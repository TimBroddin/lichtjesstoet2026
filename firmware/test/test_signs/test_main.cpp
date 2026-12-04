#include <unity.h>

#include <initializer_list>

#include "signs.h"

void setUp() {}
void tearDown() {}

static bool lit(const Frame& f, uint8_t along) { return f.at(0, along).r > 0; }
static int runs(const Frame& f) {
  int n = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    if (lit(f, y) && (y == 0 || !lit(f, y - 1))) n++;
  return n;
}
static int litRows(const Frame& f) {
  int n = 0;
  for (uint8_t y = 0; y < ALONG; y++) n += lit(f, y);
  return n;
}

void test_together_sign_starts_as_three_bands_and_ends_as_one() {
  Frame f;
  renderTogetherSign(0, f);
  TEST_ASSERT_EQUAL_INT(3, runs(f));
  renderTogetherSign(999, f);
  TEST_ASSERT_EQUAL_INT(1, runs(f));
  TEST_ASSERT_TRUE(litRows(f) <= 6);
}

void test_solo_sign_shrinks_to_a_dot() {
  Frame f;
  renderSoloSign(0, f);
  TEST_ASSERT_EQUAL_INT(1, runs(f));
  TEST_ASSERT_TRUE(litRows(f) >= 24);
  renderSoloSign(999, f);
  TEST_ASSERT_TRUE(litRows(f) <= 2);
  TEST_ASSERT_TRUE(litRows(f) >= 1);
}

void test_signs_light_whole_rings() {
  Frame a, b;
  renderTogetherSign(300, a);
  renderSoloSign(300, b);
  for (const Frame* f : {&a, &b})
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 1; x < AROUND; x++) TEST_ASSERT_TRUE(f->at(x, y) == f->at(0, y));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_together_sign_starts_as_three_bands_and_ends_as_one);
  RUN_TEST(test_solo_sign_shrinks_to_a_dot);
  RUN_TEST(test_signs_light_whole_rings);
  return UNITY_END();
}

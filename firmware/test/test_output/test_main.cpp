#include <unity.h>

#include "config.h"
#include "output.h"

void setUp() {}
void tearDown() {}

static WandOutputs out;  // big: keep it off the stack
static uint8_t wire[WIRE_BYTES], scratch[WIRE_BYTES];

static uint32_t sum() {
  uint32_t s = 0;
  for (uint8_t b : wire) s += b;
  return s;
}
static void plain() {
  out.frame.fill({0, 0, 0});
  out.star.fill({0, 0, 0, 0});
  out.fadeFrame.fill({0, 0, 0});
  out.fadeStar.fill({0, 0, 0, 0});
  out.fadeMix = 255;
  out.brightness = 255;
}

void test_a_picture_under_the_limit_goes_out_as_it_is() {
  plain();
  out.frame.at(3, 5) = {10, 20, 30};
  TEST_ASSERT_EQUAL_UINT8(255, buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch));
  TEST_ASSERT_EQUAL_UINT32(60, sum());
}

void test_a_full_picture_is_capped_and_the_light_level_comes_after() {
  plain();
  out.frame.fill({255, 255, 255});
  const uint8_t cap = buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
  TEST_ASSERT_TRUE(cap < 60);
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, POWER_MODEL) <= POWER_MODEL.limitUa);
  const uint32_t full = sum();
  out.brightness = 128;
  buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
  TEST_ASSERT_UINT32_WITHIN(full / 10, full / 2, sum());
}

// The cap dims a full picture to a fraction. Mixed before the cap, a fade-in
// would be at full strength after a tenth of its time.
void test_a_full_picture_fades_in_evenly() {
  plain();
  out.frame.fill({255, 255, 255});
  buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
  const uint32_t full = sum();
  uint32_t before = 0;
  for (int k = 0; k <= 255; k += 15) {
    out.fadeMix = (uint8_t)k;
    buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
    TEST_ASSERT_TRUE(sum() >= before);
    TEST_ASSERT_UINT32_WITHIN(full / 8, full * k / 255, sum());
    before = sum();
  }
}

// From a full picture to a sparse one: halfway, each is at half its own strength.
void test_a_full_and_a_sparse_picture_cross_over_evenly() {
  plain();
  out.fadeFrame.fill({255, 0, 0});  // what is left: all red, capped hard
  out.frame.at(0, 0) = {0, 0, 200};  // what comes: one blue LED, not capped
  out.fadeMix = 0;
  buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
  const uint32_t redAlone = sum();
  out.fadeMix = 128;
  buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
  const uint32_t both = sum();
  // Half the red and half the blue (100), within rounding down of 256 small bytes.
  TEST_ASSERT_TRUE(both <= redAlone / 2 + 110);
  TEST_ASSERT_TRUE(both >= redAlone / 2 + 90 - 256);
  uint8_t blue = 0;
  for (uint8_t b : wire)
    if (b > blue) blue = b;
  TEST_ASSERT_UINT8_WITHIN(2, 100, blue);
}

void test_any_mix_of_two_pictures_stays_under_the_limit() {
  plain();
  out.frame.fill({255, 255, 255});
  out.star.fill({255, 255, 255, 255});
  out.fadeFrame.fill({0, 255, 90});
  out.fadeStar.fill({255, 0, 0, 255});
  for (int k = 0; k <= 255; k++) {
    out.fadeMix = (uint8_t)k;
    buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, scratch);
    TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, POWER_MODEL) <= POWER_MODEL.limitUa);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_a_picture_under_the_limit_goes_out_as_it_is);
  RUN_TEST(test_a_full_picture_is_capped_and_the_light_level_comes_after);
  RUN_TEST(test_a_full_picture_fades_in_evenly);
  RUN_TEST(test_a_full_and_a_sparse_picture_cross_over_evenly);
  RUN_TEST(test_any_mix_of_two_pictures_stays_under_the_limit);
  return UNITY_END();
}

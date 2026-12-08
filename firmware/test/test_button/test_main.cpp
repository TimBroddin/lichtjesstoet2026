#include <unity.h>

#include <vector>

#include "button.h"

void setUp() {}
void tearDown() {}

struct Seen {
  ButtonEvent event;
  uint32_t at;
};

// Calls update every 5 ms from fromMs up to (not including) toMs.
static void run(Button& b, bool down, uint32_t fromMs, uint32_t toMs, std::vector<Seen>& seen) {
  for (uint32_t t = fromMs; t < toMs; t += 5) {
    ButtonEvent e = b.update(down, t);
    if (e != ButtonEvent::None) seen.push_back({e, t});
  }
}

void test_short_press() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  run(b, true, 100, 300, s);
  run(b, false, 300, 400, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::Short);
  TEST_ASSERT_TRUE(s[0].at >= 300);
}

void test_long_press_fires_at_800ms_while_held() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  run(b, true, 100, 2000, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::Long);
  TEST_ASSERT_TRUE(s[0].at >= 900 && s[0].at <= 940);
  run(b, false, 2000, 2100, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
}

void test_ten_second_hold_is_one_long_press_and_one_off() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  run(b, true, 100, 10100, s);
  run(b, false, 10100, 10300, s);
  TEST_ASSERT_EQUAL_size_t(2, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::Long);
  TEST_ASSERT_TRUE(s[1].event == ButtonEvent::Off);
  TEST_ASSERT_TRUE(s[1].at >= 3100 && s[1].at <= 3140);
}

void test_a_two_second_hold_is_only_a_long_press() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  run(b, true, 100, 2100, s);
  run(b, false, 2100, 2300, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::Long);
}

void test_held_at_switch_on_never_gives_off() {
  Button b;
  std::vector<Seen> s;
  run(b, true, 0, 10000, s);
  TEST_ASSERT_EQUAL_size_t(0, s.size());
  run(b, false, 10000, 10100, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::BootRelease);
}

void test_bounce_is_not_a_press() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  for (uint32_t t = 100; t < 160; t += 20) {
    run(b, true, t, t + 10, s);
    run(b, false, t + 10, t + 20, s);
  }
  run(b, false, 160, 400, s);
  TEST_ASSERT_EQUAL_size_t(0, s.size());
}

void test_bounce_on_release_does_not_add_a_press() {
  Button b;
  std::vector<Seen> s;
  run(b, false, 0, 100, s);
  run(b, true, 100, 300, s);
  run(b, false, 300, 305, s);
  run(b, true, 305, 310, s);
  run(b, false, 310, 315, s);
  run(b, true, 315, 320, s);
  run(b, false, 320, 500, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::Short);
}

void test_held_at_switch_on_then_a_normal_press() {
  Button b;
  std::vector<Seen> s;
  run(b, true, 0, 2500, s);
  TEST_ASSERT_EQUAL_size_t(0, s.size());
  TEST_ASSERT_TRUE(b.bootHold());
  TEST_ASSERT_EQUAL_UINT32(2000, b.heldMs(2000));
  run(b, false, 2500, 2600, s);
  TEST_ASSERT_EQUAL_size_t(1, s.size());
  TEST_ASSERT_TRUE(s[0].event == ButtonEvent::BootRelease);
  TEST_ASSERT_FALSE(b.bootHold());
  run(b, true, 3000, 3200, s);
  run(b, false, 3200, 3300, s);
  TEST_ASSERT_EQUAL_size_t(2, s.size());
  TEST_ASSERT_TRUE(s[1].event == ButtonEvent::Short);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_short_press);
  RUN_TEST(test_long_press_fires_at_800ms_while_held);
  RUN_TEST(test_ten_second_hold_is_one_long_press_and_one_off);
  RUN_TEST(test_a_two_second_hold_is_only_a_long_press);
  RUN_TEST(test_held_at_switch_on_never_gives_off);
  RUN_TEST(test_bounce_is_not_a_press);
  RUN_TEST(test_bounce_on_release_does_not_add_a_press);
  RUN_TEST(test_held_at_switch_on_then_a_normal_press);
  return UNITY_END();
}

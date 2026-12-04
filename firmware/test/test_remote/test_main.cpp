#include <unity.h>

#include <cstring>
#include <initializer_list>

#include "config.h"
#include "remote_model.h"

void setUp() {}
void tearDown() {}

static const uint8_t A[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64}, B[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA9, 0x10};
static const uint8_t EVERYONE[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const WandName NAMES[] = {{{0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64}, "Anna"}};
static char text[REMOTE_LINE];

static Heartbeat hb(uint8_t effect, bool solo, uint8_t pct) { return {solo, 0, effect, 0, pct, 0, 0}; }

// Collects what is broadcast between fromMs and toMs, asking every 10 ms.
static int collect(RemoteModel& r, uint32_t fromMs, uint32_t toMs, Message* out, int max) {
  int n = 0;
  Message m;
  for (uint32_t t = fromMs; t < toMs; t += 10)
    while (n < max && r.nextOutgoing(t, m)) out[n++] = m;
  return n;
}

void test_lists_wands_by_name_or_by_address() {
  RemoteModel r(NAMES, 1);
  r.onHeartbeat(B, hb(1, true, 42), 1000);
  r.onHeartbeat(A, hb(0, false, 87), 1000);
  TEST_ASSERT_EQUAL_UINT8(2, r.wandCount());
  r.line(0, 3000, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(">ALL  light: normal", text);
  r.line(1, 3000, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(" Anna  rain T  87% 2s", text);
  r.line(2, 3000, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(" A910  fire S  42% 2s", text);
  r.line(3, 3000, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING("", text);
}

void test_a_wand_not_heard_for_ten_seconds_is_lost() {
  RemoteModel r(NAMES, 1);
  r.onHeartbeat(A, hb(0, false, 87), 1000);
  r.line(1, 10999, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(" Anna  rain T  87% 9s", text);
  r.line(1, 11000, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(" Anna  lost 10s", text);
  r.onHeartbeat(A, hb(0, false, 80), 20000);
  r.line(1, 20500, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(" Anna  rain T  80% 0s", text);
}

void test_every_line_fits_the_screen() {
  RemoteModel r(nullptr, 0);
  r.onHeartbeat(A, hb(99, true, 100), 0);
  for (uint32_t now : {0u, 9000u, 5000000u}) {
    r.line(1, now, text, sizeof text);
    TEST_ASSERT_TRUE(strlen(text) <= 21);
  }
}

void test_the_marker_moves_and_wraps() {
  RemoteModel r(NAMES, 1);
  r.onHeartbeat(A, hb(0, false, 87), 0);
  r.onHeartbeat(B, hb(0, false, 87), 0);
  TEST_ASSERT_EQUAL_UINT8(0, r.marked());
  r.key(RemoteKey::Down, 0);
  TEST_ASSERT_EQUAL_UINT8(1, r.marked());
  r.key(RemoteKey::Down, 0);
  r.key(RemoteKey::Down, 0);
  TEST_ASSERT_EQUAL_UINT8(0, r.marked());
  r.key(RemoteKey::Up, 0);
  TEST_ASSERT_EQUAL_UINT8(2, r.marked());
}

void test_the_marker_stays_on_its_wand_when_a_new_one_appears_above_it() {
  RemoteModel r(NAMES, 1);
  r.onHeartbeat(B, hb(0, false, 87), 0);
  r.key(RemoteKey::Down, 0);  // on B
  r.onHeartbeat(A, hb(0, false, 87), 100);  // A sorts before B
  TEST_ASSERT_EQUAL_UINT8(2, r.marked());
}

void test_press_sends_next_effect_three_times_to_the_marked_row() {
  RemoteModel r(NAMES, 1);
  r.onHeartbeat(A, hb(0, false, 87), 0);
  Message m[16];
  collect(r, 0, 50, m, 16);  // lets the first light message go
  r.key(RemoteKey::Press, 100);
  int n = collect(r, 100, 400, m, 16);
  TEST_ASSERT_EQUAL_INT(3, n);
  for (int i = 0; i < 3; i++) {
    TEST_ASSERT_TRUE(m[i].command.cmd == Cmd::NextEffect);
    TEST_ASSERT_EQUAL_UINT16(m[0].command.id, m[i].command.id);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(EVERYONE, m[i].command.target, 6);
  }
  r.key(RemoteKey::Down, 400);
  r.key(RemoteKey::Press, 400);
  n = collect(r, 400, 700, m, 16);
  TEST_ASSERT_EQUAL_INT(3, n);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(A, m[0].command.target, 6);
  TEST_ASSERT_TRUE(m[0].command.id != 0);
}

void test_left_steps_the_light_and_it_is_repeated_every_second() {
  RemoteModel r(NAMES, 1);
  Message m[32];
  int n = collect(r, 0, 3000, m, 32);
  TEST_ASSERT_INT_WITHIN(1, 3, n);  // "normal", once a second
  TEST_ASSERT_TRUE(m[0].command.cmd == Cmd::Light);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, m[0].command.arg);
  r.key(RemoteKey::Left, 3000);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, r.light());
  n = collect(r, 3000, 6000, m, 32);
  TEST_ASSERT_TRUE(n >= 5);
  for (int i = 0; i < n; i++) TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, m[i].command.arg);
  TEST_ASSERT_TRUE(m[3].command.id != m[0].command.id);  // a repeat a second later is a new command
  r.key(RemoteKey::Left, 6000);
  r.key(RemoteKey::Left, 6100);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, r.light());
  r.line(0, 6100, text, sizeof text);
  TEST_ASSERT_EQUAL_STRING(">ALL  light: normal", text);
}

void test_long_press_puts_everyone_together() {
  RemoteModel r(NAMES, 1);
  Message m[16];
  collect(r, 0, 50, m, 16);
  r.key(RemoteKey::LongPress, 100);
  const int n = collect(r, 100, 300, m, 16);
  TEST_ASSERT_EQUAL_INT(3, n);
  TEST_ASSERT_TRUE(m[0].command.cmd == Cmd::Together);
  TEST_ASSERT_EQUAL_STRING("everyone together", r.lastAction());
}

void test_a_fifth_wand_is_left_out_without_harm() {
  RemoteModel r(nullptr, 0);
  for (uint8_t i = 0; i < 6; i++) {
    const uint8_t mac[6] = {1, 2, 3, 4, 5, i};
    r.onHeartbeat(mac, hb(0, false, 50), 0);
  }
  TEST_ASSERT_EQUAL_UINT8(REMOTE_MAX_WANDS, r.wandCount());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_lists_wands_by_name_or_by_address);
  RUN_TEST(test_a_wand_not_heard_for_ten_seconds_is_lost);
  RUN_TEST(test_every_line_fits_the_screen);
  RUN_TEST(test_the_marker_moves_and_wraps);
  RUN_TEST(test_the_marker_stays_on_its_wand_when_a_new_one_appears_above_it);
  RUN_TEST(test_press_sends_next_effect_three_times_to_the_marked_row);
  RUN_TEST(test_left_steps_the_light_and_it_is_repeated_every_second);
  RUN_TEST(test_long_press_puts_everyone_together);
  RUN_TEST(test_a_fifth_wand_is_left_out_without_harm);
  return UNITY_END();
}

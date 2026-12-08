#include <unity.h>

#include "config.h"
#include "sync.h"

void setUp() {}
void tearDown() {}

static const uint8_t A[6] = {1, 0, 0, 0, 0, 1}, B[6] = {1, 0, 0, 0, 0, 2}, C[6] = {1, 0, 0, 0, 0, 3};

static Heartbeat hb(uint32_t clock, uint8_t effect, uint16_t change, bool solo = false) {
  return {solo, clock, effect, change, 100, 0, 0};
}

void test_clock_jumps_forward_but_never_back() {
  Sync s(A, 0, false);
  TEST_ASSERT_EQUAL_UINT32(1000, s.sharedClock(1000));
  s.onHeartbeat(B, hb(5000, 0, 0), 1000);
  TEST_ASSERT_EQUAL_UINT32(5000, s.sharedClock(1000));
  s.onHeartbeat(C, hb(2000, 0, 0), 1100);
  TEST_ASSERT_EQUAL_UINT32(5100, s.sharedClock(1100));
}

void test_three_wands_settle_on_the_fastest_clock() {
  Sync a(A, 0, false), b(B, 0, false), c(C, 0, false);
  // b has been on for longest: its clock is furthest.
  b.onHeartbeat(C, hb(9000, 0, 0), 0);
  for (uint32_t now = 0; now < 2000; now += 500) {
    a.onHeartbeat(B, hb(b.sharedClock(now), 0, 0), now);
    c.onHeartbeat(B, hb(b.sharedClock(now), 0, 0), now);
    b.onHeartbeat(A, hb(a.sharedClock(now), 0, 0), now);
    b.onHeartbeat(C, hb(c.sharedClock(now), 0, 0), now);
  }
  TEST_ASSERT_EQUAL_UINT32(b.sharedClock(2000), a.sharedClock(2000));
  TEST_ASSERT_EQUAL_UINT32(b.sharedClock(2000), c.sharedClock(2000));
}

void test_the_highest_change_counter_wins() {
  Sync s(A, 0, false);
  TEST_ASSERT_TRUE(s.onHeartbeat(B, hb(0, 3, 5), 0));
  TEST_ASSERT_EQUAL_UINT8(3, s.effect());
  TEST_ASSERT_EQUAL_UINT16(5, s.change());
  TEST_ASSERT_FALSE(s.onHeartbeat(C, hb(0, 1, 4), 10));  // older news
  TEST_ASSERT_EQUAL_UINT8(3, s.effect());
}

void test_a_local_change_outranks_what_was_heard() {
  Sync a(A, 0, false), b(B, 0, false);
  a.onHeartbeat(B, hb(0, 3, 5), 0);
  a.localEffect(4);
  TEST_ASSERT_EQUAL_UINT16(6, a.change());
  TEST_ASSERT_TRUE(b.onHeartbeat(A, hb(0, a.effect(), a.change()), 10));
  TEST_ASSERT_EQUAL_UINT8(4, b.effect());
}

void test_equal_counters_go_to_the_higher_address() {
  Sync a(A, 1, false), b(B, 2, false);
  TEST_ASSERT_TRUE(a.onHeartbeat(B, hb(0, 2, 0), 0));
  TEST_ASSERT_FALSE(b.onHeartbeat(A, hb(0, 1, 0), 0));
  TEST_ASSERT_EQUAL_UINT8(2, a.effect());
  TEST_ASSERT_EQUAL_UINT8(2, b.effect());
}

void test_a_wand_switched_on_late_takes_the_groups_effect() {
  Sync late(C, 0, false);
  TEST_ASSERT_TRUE(late.onHeartbeat(A, hb(60000, 4, 12), 300));
  TEST_ASSERT_EQUAL_UINT8(4, late.effect());
  TEST_ASSERT_EQUAL_UINT32(60000, late.sharedClock(300));
}

void test_a_solo_wand_keeps_its_effect_and_runs_out_of_step() {
  Sync s(A, 1, true);
  TEST_ASSERT_FALSE(s.onHeartbeat(B, hb(5000, 3, 9), 1000));
  TEST_ASSERT_EQUAL_UINT8(1, s.effect());
  TEST_ASSERT_TRUE(s.effectClock(1000) - s.sharedClock(1000) >= 1000);
  s.localEffect(2);
  TEST_ASSERT_EQUAL_UINT16(0, s.change());  // its changes are not the group's business
}

void test_nobody_follows_a_solo_wand() {
  Sync s(A, 1, false);
  TEST_ASSERT_FALSE(s.onHeartbeat(B, hb(90000, 3, 50, true), 1000));
  TEST_ASSERT_EQUAL_UINT8(1, s.effect());
  TEST_ASSERT_EQUAL_UINT32(1000, s.sharedClock(1000));
}

void test_coming_back_from_solo_takes_the_groups_effect_and_clock() {
  Sync s(C, 1, true);  // the highest address: it would win a tie
  s.onHeartbeat(A, hb(5000, 3, 0), 1000);
  s.localEffect(4);
  s.setSolo(false);
  TEST_ASSERT_EQUAL_UINT32(s.sharedClock(1000), s.effectClock(1000));
  TEST_ASSERT_EQUAL_UINT32(5000, s.sharedClock(1000));
  TEST_ASSERT_TRUE(s.onHeartbeat(A, hb(5100, 3, 0), 1100));
  TEST_ASSERT_EQUAL_UINT8(3, s.effect());
}

void test_group_size_and_place() {
  Sync b(B, 0, false);
  TEST_ASSERT_EQUAL_UINT8(1, b.wandCount(0));
  TEST_ASSERT_EQUAL_UINT8(0, b.wandIndex(0));
  b.onHeartbeat(A, hb(0, 0, 0), 0);
  b.onHeartbeat(C, hb(0, 0, 0), 0);
  TEST_ASSERT_EQUAL_UINT8(3, b.wandCount(100));
  TEST_ASSERT_EQUAL_UINT8(1, b.wandIndex(100));
  // C goes solo, A goes out of range.
  b.onHeartbeat(C, hb(0, 0, 0, true), 200);
  TEST_ASSERT_EQUAL_UINT8(2, b.wandCount(300));
  TEST_ASSERT_EQUAL_UINT8(1, b.wandCount(PEER_TIMEOUT_MS + 300));
  TEST_ASSERT_EQUAL_UINT8(0, b.wandIndex(PEER_TIMEOUT_MS + 300));
}

void test_own_heartbeat_heard_back_is_ignored() {
  Sync a(A, 0, false);
  TEST_ASSERT_FALSE(a.onHeartbeat(A, hb(99999, 3, 9), 0));
  TEST_ASSERT_EQUAL_UINT8(1, a.wandCount(0));
  TEST_ASSERT_EQUAL_UINT8(0, a.effect());
}

void test_heartbeat_twice_a_second_and_at_once_after_a_change() {
  Sync a(A, 0, false);
  TEST_ASSERT_TRUE(a.heartbeatDue(0));
  TEST_ASSERT_FALSE(a.heartbeatDue(100));
  TEST_ASSERT_FALSE(a.heartbeatDue(499));
  TEST_ASSERT_TRUE(a.heartbeatDue(500));
  a.localEffect(1);
  TEST_ASSERT_TRUE(a.heartbeatDue(520));
  TEST_ASSERT_FALSE(a.heartbeatDue(540));
}

void test_repeats_are_new_only_once() {
  RecentIds r;
  TEST_ASSERT_TRUE(r.isNew(A, 7, 0));
  TEST_ASSERT_FALSE(r.isNew(A, 7, 30));
  TEST_ASSERT_FALSE(r.isNew(A, 7, 60));
  TEST_ASSERT_TRUE(r.isNew(B, 7, 60));   // same id from another sender
  TEST_ASSERT_TRUE(r.isNew(A, 8, 60));
  TEST_ASSERT_TRUE(r.isNew(A, 7, 5000)); // a restarted wand may reuse an id later
}

// The show runs from wand to wand in the order of the letters the parent gave.
void test_everyone_is_ordered_by_letter_then_address() {
  const uint8_t low[6] = {1, 1, 1, 1, 1, 1}, mid[6] = {1, 1, 1, 1, 1, 5}, high[6] = {1, 1, 1, 1, 1, 9}, me[6] = {1, 1, 1, 1, 1, 3};
  Sync s(me, 0, false);
  TEST_ASSERT_EQUAL_UINT8(1, s.everyoneCount(0));
  TEST_ASSERT_EQUAL_UINT8(0, s.everyoneIndex(0, 'B'));
  Heartbeat hb = {};
  hb.name = 'C';
  s.onHeartbeat(low, hb, 100);
  hb.name = 'A';
  hb.solo = true;  // a solo wand joins the show too
  s.onHeartbeat(high, hb, 100);
  hb.name = 0;
  hb.solo = false;
  s.onHeartbeat(mid, hb, 100);
  TEST_ASSERT_EQUAL_UINT8(4, s.everyoneCount(200));
  TEST_ASSERT_EQUAL_UINT8(1, s.everyoneIndex(200, 'B'));  // after A, before C and the nameless one
  TEST_ASSERT_EQUAL_UINT8(2, s.everyoneIndex(200, 'D'));  // after A and C
  TEST_ASSERT_EQUAL_UINT8(2, s.everyoneIndex(200, 0));    // nameless: after the letters, before the higher address
  TEST_ASSERT_EQUAL_UINT8(0, s.everyoneIndex(200, 'A'));  // the same letter twice: by address, and mine is the lower
  // A wand that has gone quiet is not waited for.
  TEST_ASSERT_EQUAL_UINT8(1, s.everyoneCount(100 + PEER_TIMEOUT_MS));
  TEST_ASSERT_EQUAL_UINT8(0, s.everyoneIndex(100 + PEER_TIMEOUT_MS, 'D'));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_clock_jumps_forward_but_never_back);
  RUN_TEST(test_three_wands_settle_on_the_fastest_clock);
  RUN_TEST(test_the_highest_change_counter_wins);
  RUN_TEST(test_a_local_change_outranks_what_was_heard);
  RUN_TEST(test_equal_counters_go_to_the_higher_address);
  RUN_TEST(test_a_wand_switched_on_late_takes_the_groups_effect);
  RUN_TEST(test_a_solo_wand_keeps_its_effect_and_runs_out_of_step);
  RUN_TEST(test_nobody_follows_a_solo_wand);
  RUN_TEST(test_coming_back_from_solo_takes_the_groups_effect_and_clock);
  RUN_TEST(test_group_size_and_place);
  RUN_TEST(test_own_heartbeat_heard_back_is_ignored);
  RUN_TEST(test_heartbeat_twice_a_second_and_at_once_after_a_change);
  RUN_TEST(test_repeats_are_new_only_once);
  RUN_TEST(test_everyone_is_ordered_by_letter_then_address);
  return UNITY_END();
}

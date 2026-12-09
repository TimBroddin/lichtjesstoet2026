#include <unity.h>

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "config.h"
#include "effects/effect.h"
#include "remote_model.h"
#include "remote_ring.h"

void setUp() {}
void tearDown() {}

static const uint8_t W1[6] = {0xB4, 0x8A, 0x0A, 0x80, 0xF6, 0x48};
static const uint8_t W2[6] = {0xB4, 0x8A, 0x0A, 0x81, 0x93, 0x94};
static const uint8_t W3[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64};
static const uint8_t ALL[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static char lines[REMOTE_LINES][REMOTE_LINE];
static Message sent[32];
static int sentCount;

static Heartbeat hb(char name, uint8_t effect, bool solo, uint8_t pct, uint8_t light = LIGHT_NORMAL, uint8_t autoMinutes = 0,
                    uint8_t colour = 0, uint8_t star = STAR_AS_EFFECT) {
  return {solo, 0, effect, 0, pct, colour, light, name, autoMinutes, star};
}
// Everything the remote broadcasts from `from` to `to`, a loop pass every 10 ms.
static void run(RemoteModel& r, uint32_t from, uint32_t to) {
  for (uint32_t t = from; t <= to; t += 10) {
    r.tick(t);
    Message m;
    while (r.nextOutgoing(t, m) && sentCount < 32) sent[sentCount++] = m;
  }
}
static int commands(Cmd cmd) {
  int n = 0;
  for (int i = 0; i < sentCount; i++) n += sent[i].type == MsgType::Command && sent[i].command.cmd == cmd;
  return n;
}
static const Command* lastCommand() {
  const Command* c = nullptr;
  for (int i = 0; i < sentCount; i++)
    if (sent[i].type == MsgType::Command) c = &sent[i].command;
  return c;
}
static const StateMsg* lastState() {
  const StateMsg* s = nullptr;
  for (int i = 0; i < sentCount; i++)
    if (sent[i].type == MsgType::State) s = &sent[i].state;
  return s;
}
static void keys(RemoteModel& r, uint32_t now, const char* which) {
  for (const char* k = which; *k; k++)
    r.key(*k == 'u' ? RemoteKey::Up : *k == 'd' ? RemoteKey::Down : *k == 'l' ? RemoteKey::Left : *k == 'p' ? RemoteKey::Press : RemoteKey::LongPress, now);
}
// A remote that hears the three wands: C (fire, solo, 75 %), A and B (snow, together).
static void three(RemoteModel& r, uint32_t now) {
  r.onHeartbeat(W1, hb('C', 1, true, 75, LIGHT_NORMAL, 0, 2), now);
  r.onHeartbeat(W2, hb('A', 5, false, 92), now);
  r.onHeartbeat(W3, hb('B', 5, false, 88), now);
}

// ---- home ----

void test_home_says_in_words_what_each_wand_is_doing_in_letter_order() {
  RemoteModel r;
  r.screen(0, lines);
  TEST_ASSERT_EQUAL_STRING("no wand heard yet", lines[1]);
  three(r, 1000);
  r.screen(1000, lines);
  TEST_ASSERT_EQUAL_STRING("A\tsnow\ttogether\t92%", lines[0]);
  TEST_ASSERT_EQUAL_STRING("B\tsnow\ttogether\t88%", lines[1]);
  TEST_ASSERT_EQUAL_STRING("C\tfire\tsolo\t75%", lines[2]);
  TEST_ASSERT_EQUAL_STRING("", lines[3]);
  TEST_ASSERT_EQUAL_STRING("press: menu", lines[4]);
  TEST_ASSERT_TRUE(r.onHome());
}

void test_a_wand_without_a_name_shows_the_end_of_its_address_after_the_named_ones() {
  RemoteModel r;
  r.onHeartbeat(W1, hb(0, 0, false, 100), 0);
  r.onHeartbeat(W3, hb('Z', 0, false, 100), 0);
  r.screen(0, lines);
  TEST_ASSERT_EQUAL_STRING("Z\train\ttogether\t100%", lines[0]);
  TEST_ASSERT_EQUAL_STRING("48\train\ttogether\t100%", lines[1]);
  // Named later, it moves to its place.
  r.onHeartbeat(W1, hb('D', 0, false, 100), 100);
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("D\train\ttogether\t100%", lines[0]);
  TEST_ASSERT_EQUAL_STRING("Z\train\ttogether\t100%", lines[1]);
}

void test_a_wand_not_heard_for_ten_seconds_is_lost() {
  RemoteModel r;
  three(r, 0);
  r.onHeartbeat(W2, hb('A', 5, false, 92), 9000);
  r.onHeartbeat(W3, hb('B', 5, false, 88), 9000);
  r.screen(12000, lines);
  TEST_ASSERT_EQUAL_STRING("A\tsnow\ttogether\t92%", lines[0]);
  TEST_ASSERT_EQUAL_STRING("C\tlost 12s", lines[2]);
}

void test_a_low_battery_blinks() {
  RemoteModel r;
  r.onHeartbeat(W1, hb('A', 0, false, 19), 0);
  r.onHeartbeat(W2, hb('B', 0, false, 20), 0);
  r.screen(1000, lines);
  TEST_ASSERT_EQUAL_STRING("A\train\ttogether\t19%", lines[0]);
  r.screen(1500, lines);
  TEST_ASSERT_EQUAL_STRING("A\train\ttogether\t", lines[0]);
  TEST_ASSERT_EQUAL_STRING("B\train\ttogether\t20%", lines[1]);  // 20 is not low
}

// ---- the menu ----

void test_press_opens_the_menu_and_it_scrolls() {
  RemoteModel r;
  three(r, 0);
  keys(r, 100, "p");
  TEST_ASSERT_FALSE(r.onHome());
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: snow", lines[0]);  // what the wands that are together show
  TEST_ASSERT_EQUAL_STRING("   Everyone together", lines[1]);
  TEST_ASSERT_EQUAL_STRING("   Light: normal", lines[2]);
  TEST_ASSERT_EQUAL_STRING("   Show!", lines[3]);
  TEST_ASSERT_EQUAL_STRING("   Auto change: off", lines[4]);
  keys(r, 200, "ddddd");  // to the first wand
  r.screen(200, lines);
  TEST_ASSERT_EQUAL_STRING("   Show!", lines[0]);
  TEST_ASSERT_EQUAL_STRING("> Wand A", lines[2]);
  TEST_ASSERT_EQUAL_STRING("   Wand C", lines[4]);
  keys(r, 300, "ddd");  // past the last line: round to the top
  r.screen(300, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: snow", lines[0]);
  keys(r, 400, "u");  // and back up to the last
  r.screen(400, lines);
  TEST_ASSERT_EQUAL_STRING("> Wand C", lines[4]);
}

void test_left_goes_back_one_level_and_a_long_press_goes_home() {
  RemoteModel r;
  three(r, 0);
  keys(r, 100, "pp");  // menu, effect list
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> snow", lines[2]);  // the list opens at the current effect
  keys(r, 200, "l");
  r.screen(200, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: snow", lines[0]);
  keys(r, 300, "l");
  TEST_ASSERT_TRUE(r.onHome());
  keys(r, 400, "l");  // left at home does nothing
  TEST_ASSERT_TRUE(r.onHome());
  keys(r, 500, "pdddddpdddddp");  // menu, wand A, its name picker
  TEST_ASSERT_FALSE(r.onHome());
  keys(r, 600, "P");
  TEST_ASSERT_TRUE(r.onHome());
}

void test_thirty_seconds_without_a_key_goes_home() {
  RemoteModel r;
  three(r, 0);
  keys(r, 1000, "pd");
  r.tick(1000 + REMOTE_IDLE_MS - 100);
  TEST_ASSERT_FALSE(r.onHome());
  r.tick(1000 + REMOTE_IDLE_MS);
  TEST_ASSERT_TRUE(r.onHome());
}

void test_an_effect_for_all_is_sent_three_times_and_said_for_two_seconds() {
  RemoteModel r;
  three(r, 0);
  sentCount = 0;
  keys(r, 100, "ppddd");  // menu, list (at snow, number 5), down to aurora (8)
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> aurora", lines[2]);
  keys(r, 100, "p");
  run(r, 100, 400);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetEffect));
  TEST_ASSERT_EQUAL_UINT8(8, lastCommand()->arg);
  TEST_ASSERT_TRUE(isForAll(lastCommand()->target));
  r.screen(400, lines);
  TEST_ASSERT_EQUAL_STRING("aurora: all wands", lines[4]);
  TEST_ASSERT_EQUAL_STRING("> aurora", lines[2]);  // the list stays open for the next try
  r.screen(100 + REMOTE_FEEDBACK_MS, lines);
  TEST_ASSERT_EQUAL_STRING("   candy cane", lines[4]);
  // A second choice gets a new number, so the wands do not take it for a repeat.
  const uint16_t first = lastCommand()->id;
  keys(r, 3000, "dp");
  run(r, 3000, 3200);
  TEST_ASSERT_EQUAL_UINT8(9, lastCommand()->arg);
  TEST_ASSERT_TRUE(lastCommand()->id != first);
}

void test_everyone_together_and_the_show() {
  RemoteModel r;
  three(r, 0);
  sentCount = 0;
  keys(r, 100, "pdp");
  run(r, 100, 300);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::Together));
  TEST_ASSERT_TRUE(isForAll(lastCommand()->target));
  r.screen(300, lines);
  TEST_ASSERT_EQUAL_STRING("everyone together", lines[4]);
  keys(r, 400, "ddp");
  run(r, 400, 600);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::Show));
  TEST_ASSERT_TRUE(isForAll(lastCommand()->target));
}

void test_light_and_auto_change_step_and_go_out_with_the_state() {
  RemoteModel r;
  three(r, 0);
  sentCount = 0;
  run(r, 0, 50);
  TEST_ASSERT_NULL(lastState());  // nothing was chosen yet: see "restarting the remote"
  keys(r, 100, "pddp");  // Light
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Light: dim", lines[2]);
  sentCount = 0;
  run(r, 100, 120);  // at once, not at the next full second
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  keys(r, 200, "p");
  keys(r, 300, "p");
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, r.light());  // normal, dim, dark and round
  sentCount = 0;
  run(r, 300, 2500);  // back at normal it still goes out: the wands are dark until they hear it
  TEST_ASSERT_NOT_NULL(lastState());
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, lastState()->light);
  const uint8_t steps[4] = {1, 2, 5, 0};
  keys(r, 400, "dd");  // Auto change
  for (uint8_t want : steps) {
    keys(r, 500, "p");
    TEST_ASSERT_EQUAL_UINT8(want, r.autoMinutes());
  }
  keys(r, 600, "pp");
  r.screen(600, lines);
  TEST_ASSERT_EQUAL_STRING("> Auto change: 2 min", lines[2]);  // the marked line sits in the middle
  TEST_ASSERT_EQUAL_STRING("new effect every 2 min", lines[4]);
  r.screen(600 + REMOTE_FEEDBACK_MS, lines);
  TEST_ASSERT_EQUAL_STRING("   Wand B", lines[4]);
  sentCount = 0;
  run(r, 600, 620);
  TEST_ASSERT_EQUAL_UINT8(2, lastState()->autoMinutes);
  TEST_ASSERT_EQUAL_INT(0, commands(Cmd::SetEffect));
}

void test_the_state_goes_out_once_a_second() {
  RemoteModel r;
  three(r, 0);
  keys(r, 0, "pddpP");  // light to dim
  sentCount = 0;
  run(r, 0, 5000);
  int states = 0;
  for (int i = 0; i < sentCount; i++) states += sent[i].type == MsgType::State;
  TEST_ASSERT_INT_WITHIN(1, 6, states);
}

// ---- restarting the remote ----
// A remote that is switched on knows nothing of what was set before. Until
// the parent chooses a light or an automatic change on it, it sends only what
// the wands themselves say, so it cannot undo anything.

void test_a_remote_on_which_nothing_was_chosen_sends_no_state() {
  RemoteModel r;
  sentCount = 0;
  run(r, 0, 10000);
  TEST_ASSERT_EQUAL_INT(0, sentCount);
  three(r, 10000);  // wands at normal light, no automatic change
  run(r, 10000, 20000);
  TEST_ASSERT_EQUAL_INT(0, sentCount);
}

void test_a_restarted_remote_takes_light_and_auto_change_from_the_wands() {
  RemoteModel r;
  sentCount = 0;
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_DIM, 2), 1510);
  run(r, 1510, 1600);
  TEST_ASSERT_NOT_NULL(lastState());  // and repeats it, or the wands would let go after a minute
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(2, lastState()->autoMinutes);
  // A wand that says "normal, off" (it was switched on later) does not change it.
  r.onHeartbeat(W2, hb('B', 0, false, 90, LIGHT_NORMAL, 0), 1700);
  sentCount = 0;
  run(r, 1700, 3000);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(2, lastState()->autoMinutes);
}

// The wand heard first was switched on a moment ago and knows nothing; her
// sisters still have dim and two minutes. They must keep them.
void test_a_wand_that_knows_nothing_heard_first_does_not_reset_her_sisters() {
  RemoteModel r;
  sentCount = 0;
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_NORMAL, 0), 1000);
  run(r, 1000, 1400);
  TEST_ASSERT_EQUAL_INT(0, sentCount);
  r.onHeartbeat(W2, hb('B', 0, false, 90, LIGHT_DIM, 2), 1400);
  run(r, 1400, 1500);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(2, lastState()->autoMinutes);
  TEST_ASSERT_EQUAL_UINT8(2, r.autoMinutes());
}

// Also minutes later: wands that come into range are followed, not overruled.
void test_wands_that_come_into_range_later_are_followed_too() {
  RemoteModel r;
  sentCount = 0;
  run(r, 0, 120000);
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_NORMAL, 5), 120000);
  run(r, 120000, 121000);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(5, lastState()->autoMinutes);
}

// Once the parent has chosen on this remote, the remote is right.
void test_what_the_parent_chose_is_not_changed_by_what_a_wand_says() {
  RemoteModel r;
  three(r, 0);
  keys(r, 100, "pddddpppp");  // Auto change: 1, 2, 5 and off again
  TEST_ASSERT_EQUAL_UINT8(0, r.autoMinutes());
  r.onHeartbeat(W1, hb('C', 1, true, 75, LIGHT_DIM, 2), 200);  // a wand that missed it all
  sentCount = 0;
  run(r, 200, 1500);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(0, lastState()->autoMinutes);
}

// A light chosen in the first moment, before any wand was heard, stands.
void test_a_choice_made_before_any_wand_was_heard_stands() {
  RemoteModel r;
  keys(r, 100, "pddp");  // light to dim
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_NORMAL, 2), 300);
  sentCount = 0;
  run(r, 300, 1500);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(0, lastState()->autoMinutes);
}

// ---- one wand ----

static void openWandC(RemoteModel& r, uint32_t now) { keys(r, now, "Ppdddddddp"); }  // home, menu, 7 down: Wand C

void test_a_wands_own_screen() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: fire", lines[0]);
  TEST_ASSERT_EQUAL_STRING("   Together: no", lines[1]);
  TEST_ASSERT_EQUAL_STRING("   Colour: yellow", lines[2]);
  TEST_ASSERT_EQUAL_STRING("   Star: as effect", lines[3]);
  TEST_ASSERT_EQUAL_STRING("   Find it", lines[4]);
  // Six lines on a screen of five: it moves along with the marker.
  keys(r, 100, "ddddd");
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("   Together: no", lines[0]);
  TEST_ASSERT_EQUAL_STRING("   Find it", lines[3]);
  TEST_ASSERT_EQUAL_STRING("> Name: C", lines[4]);
  keys(r, 100, "d");  // and round to the top
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: fire", lines[0]);
}

void test_the_stars_colour_for_one_wand() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  sentCount = 0;
  keys(r, 100, "dddp");  // Star: from "as effect" to the first colour
  run(r, 100, 300);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetStar));
  TEST_ASSERT_EQUAL_UINT8(1, lastCommand()->arg);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(W1, lastCommand()->target, 6);
  r.screen(300, lines);
  TEST_ASSERT_EQUAL_STRING("wand C: red star", lines[4]);
  // The screen follows what the wand says.
  r.onHeartbeat(W1, hb('C', 1, true, 75, LIGHT_NORMAL, 0, 2, 1), 400);
  r.screen(3000, lines);
  TEST_ASSERT_EQUAL_STRING("> Star: red", lines[2]);
  // After white comes "as effect" again.
  r.onHeartbeat(W1, hb('C', 1, true, 75, LIGHT_NORMAL, 0, 2, STAR_WHITE), 3000);
  r.screen(3000, lines);
  TEST_ASSERT_EQUAL_STRING("> Star: white", lines[2]);
  sentCount = 0;
  keys(r, 3000, "p");
  run(r, 3000, 3200);
  TEST_ASSERT_EQUAL_UINT8(STAR_AS_EFFECT, lastCommand()->arg);
  r.screen(3200, lines);
  TEST_ASSERT_EQUAL_STRING("wand C: star as effect", lines[4]);
}

void test_an_effect_for_one_wand_goes_to_that_wand_only() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  sentCount = 0;
  keys(r, 100, "pdp");  // its list opens at fire (1); one down: liquid light
  run(r, 100, 300);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetEffect));
  TEST_ASSERT_EQUAL_UINT8(2, lastCommand()->arg);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(W1, lastCommand()->target, 6);
  r.screen(300, lines);
  TEST_ASSERT_EQUAL_STRING("liquid light: wand C", lines[4]);
  keys(r, 400, "l");  // back to the wand, not to the menu
  r.screen(3000, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: fire", lines[0]);
}

void test_together_colour_and_find_for_one_wand() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  sentCount = 0;
  keys(r, 100, "dp");  // Together: C is solo, so this asks it back
  run(r, 100, 300);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetSolo));
  TEST_ASSERT_EQUAL_UINT8(0, lastCommand()->arg);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(W1, lastCommand()->target, 6);
  // The screen follows what the wand says, not what was asked.
  r.onHeartbeat(W1, hb('C', 5, false, 75, LIGHT_NORMAL, 0, 2), 400);
  r.screen(3000, lines);
  TEST_ASSERT_EQUAL_STRING("> Together: yes", lines[1]);
  keys(r, 3000, "p");
  run(r, 3000, 3200);
  TEST_ASSERT_EQUAL_UINT8(1, lastCommand()->arg);  // and now it asks for solo

  keys(r, 4000, "dp");  // Colour: from yellow to the next
  run(r, 4000, 4200);
  TEST_ASSERT_TRUE(lastCommand()->cmd == Cmd::SetColour);
  TEST_ASSERT_EQUAL_UINT8(3, lastCommand()->arg);
  r.screen(4200, lines);
  TEST_ASSERT_EQUAL_STRING("wand C: green", lines[4]);
  keys(r, 5000, "ddp");  // Find it
  run(r, 5000, 5200);
  TEST_ASSERT_TRUE(lastCommand()->cmd == Cmd::Find);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(W1, lastCommand()->target, 6);
  r.screen(5200, lines);
  TEST_ASSERT_EQUAL_STRING("wand C is blinking", lines[4]);
}

void test_the_colour_after_the_last_is_the_first() {
  RemoteModel r;
  r.onHeartbeat(W1, hb('A', 0, false, 100, LIGHT_NORMAL, 0, PALETTE_SIZE - 1), 0);
  sentCount = 0;
  keys(r, 100, "pdddddpddp");
  run(r, 100, 300);
  TEST_ASSERT_TRUE(lastCommand()->cmd == Cmd::SetColour);
  TEST_ASSERT_EQUAL_UINT8(0, lastCommand()->arg);
}

void test_naming_a_wand() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  sentCount = 0;
  keys(r, 100, "dddddp");  // Name
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("Letter for wand C:", lines[0]);
  TEST_ASSERT_NOT_NULL(strstr(lines[2], "<  C  >"));  // starts at the letter it has
  keys(r, 200, "dd");
  r.screen(200, lines);
  TEST_ASSERT_NOT_NULL(strstr(lines[2], "<  E  >"));
  keys(r, 300, "l");  // left: nothing is sent
  run(r, 300, 500);
  TEST_ASSERT_EQUAL_INT(0, commands(Cmd::SetName));
  keys(r, 600, "puuu");  // again: C, then up three times goes round past A to Z
  r.screen(600, lines);
  TEST_ASSERT_NOT_NULL(strstr(lines[2], "<  Z  >"));
  keys(r, 700, "d");  // and down from Z is A
  keys(r, 700, "p");
  run(r, 700, 900);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetName));
  TEST_ASSERT_EQUAL_UINT8('A', lastCommand()->arg);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(W1, lastCommand()->target, 6);
  r.screen(900, lines);
  TEST_ASSERT_EQUAL_STRING("wand C is now A", lines[4]);
  // Once the wand says so itself, it is A everywhere, and still this wand's screen.
  r.onHeartbeat(W1, hb('A', 1, true, 75, LIGHT_NORMAL, 0, 2), 1000);
  r.screen(4000, lines);
  TEST_ASSERT_EQUAL_STRING("> Name: A", lines[4]);
  TEST_ASSERT_EQUAL_STRING("   Together: no", lines[0]);
  // Back in the menu the marker is on this wand, though it moved up the list
  // (it now comes before the other A, by address).
  keys(r, 4000, "lp");
  r.screen(4000, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: fire", lines[0]);
}

void test_a_wand_without_a_name_gets_its_first_letter() {
  RemoteModel r;
  r.onHeartbeat(W1, hb(0, 0, false, 100), 0);
  sentCount = 0;
  keys(r, 100, "pdddddpddddd");
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Name: none (48)", lines[4]);
  keys(r, 100, "pp");  // the picker starts at A
  run(r, 100, 300);
  TEST_ASSERT_EQUAL_UINT8('A', lastCommand()->arg);
}

// ---- nothing there ----

void test_keys_with_no_wand_do_no_harm() {
  RemoteModel r;
  sentCount = 0;
  keys(r, 100, "p");
  r.screen(100, lines);
  TEST_ASSERT_EQUAL_STRING("> Effect: -", lines[0]);
  TEST_ASSERT_EQUAL_STRING("   Auto change: off", lines[4]);
  keys(r, 200, "pddddddddddddp");  // the effect list, round and round, and choose
  run(r, 200, 400);
  TEST_ASSERT_EQUAL_INT(REPEATS, commands(Cmd::SetEffect));
  keys(r, 500, "luuuuuuppppdpdpdplllPudlp");
  for (uint32_t t = 500; t < 40000; t += 500) {
    r.tick(t);
    r.screen(t, lines);
    for (auto& line : lines) TEST_ASSERT_TRUE(strlen(line) < REMOTE_LINE - 1);  // a line that was cut would be full
  }
}

void test_more_wands_than_fit_do_no_harm() {
  RemoteModel r;
  for (uint8_t i = 0; i < 12; i++) {
    const uint8_t mac[6] = {1, 2, 3, 4, 5, i};
    r.onHeartbeat(mac, hb((char)('L' - i), i % 11, i % 2, 50), 0);
  }
  TEST_ASSERT_EQUAL_UINT8(REMOTE_MAX_WANDS, r.wandCount());
  r.screen(0, lines);
  TEST_ASSERT_EQUAL_STRING("press: menu", lines[4]);
  keys(r, 100, "p");
  for (int i = 0; i < 30; i++) {
    keys(r, 100, "d");
    r.screen(100, lines);
    int marked = 0;
    for (auto& line : lines) marked += line[0] == '>';
    TEST_ASSERT_EQUAL_INT(1, marked);  // the marker is always on the screen
  }
}

// ---- the status light ----
// How often the light comes on, and for how many milliseconds, from `from` up to `to`.
static int flashes(const RemoteModel& r, uint32_t from, uint32_t to) {
  int n = 0;
  for (uint32_t t = from; t < to; t++) n += r.lamp(t) && !(t > from && r.lamp(t - 1));
  return n;
}
static int litMs(const RemoteModel& r, uint32_t from, uint32_t to) {
  int n = 0;
  for (uint32_t t = from; t < to; t++) n += r.lamp(t);
  return n;
}

void test_the_light_flashes_once_every_two_seconds_when_all_wands_are_heard() {
  RemoteModel r;
  three(r, 0);
  TEST_ASSERT_EQUAL_INT(1, flashes(r, 2000, 4000));
  TEST_ASSERT_EQUAL_INT(REMOTE_LAMP_FLASH_MS, litMs(r, 2000, 4000));
  TEST_ASSERT_EQUAL_INT(1, flashes(r, 4000, 6000));
}

void test_the_light_flashes_twice_when_a_wand_is_lost() {
  RemoteModel r;
  three(r, 0);
  TEST_ASSERT_EQUAL_INT(1, flashes(r, 8000, 10000));   // heard 8 to 10 s ago: not lost yet
  r.onHeartbeat(W2, hb('A', 5, false, 92), 9000);
  r.onHeartbeat(W3, hb('B', 5, false, 88), 9000);
  TEST_ASSERT_EQUAL_INT(2, flashes(r, 12000, 14000));  // C is lost
  TEST_ASSERT_EQUAL_INT(2 * REMOTE_LAMP_FLASH_MS, litMs(r, 12000, 14000));
  r.onHeartbeat(W1, hb('C', 1, true, 75), 14000);      // and back
  TEST_ASSERT_EQUAL_INT(1, flashes(r, 14000, 16000));
}

void test_the_light_flashes_twice_when_a_wands_cell_is_low() {
  RemoteModel r;
  r.onHeartbeat(W1, hb('A', 0, false, 20), 0);  // 20 is not low
  TEST_ASSERT_EQUAL_INT(1, flashes(r, 2000, 4000));
  r.onHeartbeat(W1, hb('A', 0, false, 19), 4000);
  TEST_ASSERT_EQUAL_INT(2, flashes(r, 4000, 6000));
}

void test_the_light_flashes_twice_while_no_wand_is_heard() {
  RemoteModel r;
  TEST_ASSERT_EQUAL_INT(2, flashes(r, 0, 2000));
}

void test_the_light_stays_on_a_moment_when_something_is_sent() {
  RemoteModel r;
  three(r, 0);
  sentCount = 0;
  keys(r, 2500, "pdp");  // menu, Everyone together
  run(r, 2500, 2600);
  TEST_ASSERT_EQUAL_INT(3, commands(Cmd::Together));
  TEST_ASSERT_EQUAL_INT(REMOTE_LAMP_SENT_MS, litMs(r, 2500, 2500 + REMOTE_LAMP_SENT_MS));
  TEST_ASSERT_FALSE(r.lamp(2500 + REMOTE_LAMP_SENT_MS));
  keys(r, 6500, "l");  // a key that sends nothing lights nothing
  TEST_ASSERT_FALSE(r.lamp(6500));
}

// ---- two remotes ----
void test_a_remote_takes_over_what_another_remote_says() {
  RemoteModel r;
  three(r, 0);
  sentCount = 0;
  r.onState({LIGHT_DIM, 2}, 1000);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, r.light());
  TEST_ASSERT_EQUAL_UINT8(2, r.autoMinutes());
  run(r, 1000, 2500);
  TEST_ASSERT_NOT_NULL(lastState());
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, lastState()->light);
  TEST_ASSERT_EQUAL_UINT8(2, lastState()->autoMinutes);
}

void test_what_another_remote_said_is_not_undone_by_a_wand() {
  RemoteModel r;
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_DARK, 5), 0);  // nothing chosen here: it follows the wand
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DARK, r.light());
  r.onState({LIGHT_NORMAL, 0}, 1000);
  r.onHeartbeat(W1, hb('A', 0, false, 90, LIGHT_DARK, 5), 1500);  // the wand missed that State
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, r.light());
  TEST_ASSERT_EQUAL_UINT8(0, r.autoMinutes());
  sentCount = 0;
  run(r, 1500, 3000);
  TEST_ASSERT_NOT_NULL(lastState());  // and it says so to the wands
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, lastState()->light);
}

void test_a_choice_on_this_remote_stands_for_three_seconds() {
  RemoteModel r;
  three(r, 0);
  keys(r, 1000, "pddp");  // menu, Light: dim
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, r.light());
  r.onState({LIGHT_NORMAL, 0}, 2000);  // the other remote's old message, still on its way
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, r.light());
  r.onState({LIGHT_NORMAL, 0}, 1000 + REMOTE_OWN_CHOICE_MS);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, r.light());
}

void test_a_state_that_makes_no_sense_is_ignored() {
  RemoteModel r;
  three(r, 0);
  r.onState({7, 0}, 1000);
  r.onState({LIGHT_DIM, 9}, 1000);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, r.light());
  TEST_ASSERT_EQUAL_UINT8(0, r.autoMinutes());
  sentCount = 0;
  run(r, 1000, 2500);
  TEST_ASSERT_NULL(lastState());  // and it still counts as nothing chosen
}

// ---- the facts of a screen (what the M5Stack draws from) ----
static const uint8_t W4[6] = {0xB4, 0x8A, 0x0A, 0x00, 0x00, 0x04};
static const uint8_t W5[6] = {0xB4, 0x8A, 0x0A, 0x00, 0x00, 0x05};
static const uint8_t W6[6] = {0xB4, 0x8A, 0x0A, 0x00, 0x00, 0x06};
static RemoteView v;

void test_the_view_has_every_wand() {
  RemoteModel r;
  three(r, 0);  // C fire solo 75 % colour 2; A and B snow together
  r.onHeartbeat(W4, hb('D', 9, false, 19, LIGHT_NORMAL, 0, 7), 0);
  r.onHeartbeat(W5, hb('E', 3, false, 100, LIGHT_NORMAL, 0, 4), 0);
  r.onHeartbeat(W6, hb(0, 0, false, 250), 0);  // no name; a cell that says more than 100
  for (const uint8_t* w : {W2, W3, W4, W5, W6}) {
    Heartbeat again = w == W2 ? hb('A', 5, false, 92) : w == W3 ? hb('B', 5, false, 88) : w == W4 ? hb('D', 9, false, 19, LIGHT_NORMAL, 0, 7)
                      : w == W5 ? hb('E', 3, false, 100, LIGHT_NORMAL, 0, 4) : hb(0, 0, false, 250);
    r.onHeartbeat(w, again, 9000);
  }
  r.view(12000, v);
  TEST_ASSERT_EQUAL(RemoteScreen::Home, v.screen);
  TEST_ASSERT_EQUAL_UINT8(6, v.wandCount);
  TEST_ASSERT_EQUAL_STRING("A", v.wands[0].who);
  TEST_ASSERT_EQUAL_UINT8(5, v.wands[0].effect);
  TEST_ASSERT_FALSE(v.wands[0].solo);
  TEST_ASSERT_EQUAL_UINT8(92, v.wands[0].pct);
  TEST_ASSERT_FALSE(v.wands[0].lost);
  TEST_ASSERT_FALSE(v.wands[0].low);
  TEST_ASSERT_EQUAL_STRING("C", v.wands[2].who);  // not heard since 0
  TEST_ASSERT_TRUE(v.wands[2].lost);
  TEST_ASSERT_EQUAL_UINT16(12, v.wands[2].lostSeconds);
  TEST_ASSERT_EQUAL_UINT8(1, v.wands[2].effect);  // what it was doing
  TEST_ASSERT_TRUE(v.wands[2].solo);
  TEST_ASSERT_EQUAL_UINT8(2, v.wands[2].colour);
  TEST_ASSERT_EQUAL_STRING("D", v.wands[3].who);
  TEST_ASSERT_TRUE(v.wands[3].low);
  TEST_ASSERT_EQUAL_UINT8(19, v.wands[3].pct);
  TEST_ASSERT_EQUAL_UINT8(7, v.wands[3].colour);
  TEST_ASSERT_EQUAL_STRING("06", v.wands[5].who);  // the end of its address
  TEST_ASSERT_EQUAL_UINT8(100, v.wands[5].pct);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, v.light);
  TEST_ASSERT_EQUAL_UINT8(0, v.autoMinutes);
}

void test_the_view_of_the_menu() {
  RemoteModel r;
  three(r, 0);
  keys(r, 100, "p");
  r.view(200, v);
  TEST_ASSERT_EQUAL(RemoteScreen::Menu, v.screen);
  TEST_ASSERT_EQUAL_STRING("Menu", v.title);
  TEST_ASSERT_EQUAL_INT8(-1, v.titleColour);
  TEST_ASSERT_EQUAL_UINT8(8, v.rowCount);
  TEST_ASSERT_EQUAL_UINT8(0, v.cursor);
  TEST_ASSERT_EQUAL_STRING("Effect", v.rows[0].name);
  TEST_ASSERT_EQUAL_STRING("snow", v.rows[0].value);
  TEST_ASSERT_EQUAL_STRING("Everyone together", v.rows[1].name);
  TEST_ASSERT_EQUAL_STRING("", v.rows[1].value);
  TEST_ASSERT_EQUAL_STRING("Light", v.rows[2].name);
  TEST_ASSERT_EQUAL_STRING("normal", v.rows[2].value);
  TEST_ASSERT_EQUAL_STRING("Show!", v.rows[3].name);
  TEST_ASSERT_EQUAL_STRING("Auto change", v.rows[4].name);
  TEST_ASSERT_EQUAL_STRING("off", v.rows[4].value);
  TEST_ASSERT_EQUAL_STRING("Wand A", v.rows[5].name);
  TEST_ASSERT_EQUAL_STRING("", v.rows[5].value);
  TEST_ASSERT_EQUAL_INT8(0, v.rows[5].colour);
  TEST_ASSERT_FALSE(v.rows[5].lost);
  TEST_ASSERT_EQUAL_STRING("Wand C", v.rows[7].name);
  TEST_ASSERT_EQUAL_INT8(2, v.rows[7].colour);
  TEST_ASSERT_EQUAL_INT8(-1, v.rows[0].colour);

  keys(r, 300, "ddddp");  // Auto change: one step
  r.view(400, v);
  TEST_ASSERT_EQUAL_UINT8(4, v.cursor);
  TEST_ASSERT_EQUAL_STRING("1 min", v.rows[4].value);
  TEST_ASSERT_EQUAL_UINT8(1, v.autoMinutes);
  r.view(20000, v);  // nobody heard for twenty seconds
  TEST_ASSERT_TRUE(v.rows[5].lost);
}

void test_the_view_of_the_effect_list() {
  RemoteModel r;
  three(r, 0);
  keys(r, 100, "pp");
  r.view(200, v);
  TEST_ASSERT_EQUAL(RemoteScreen::Effects, v.screen);
  TEST_ASSERT_EQUAL_STRING("Effect: all wands", v.title);
  TEST_ASSERT_EQUAL_UINT8(EFFECT_COUNT, v.rowCount);
  TEST_ASSERT_EQUAL_UINT8(5, v.cursor);  // on what the group shows: snow
  TEST_ASSERT_EQUAL_STRING("snow", v.rows[5].name);
  TEST_ASSERT_EQUAL_STRING("candy cane", v.rows[10].name);
  RemoteModel one;
  three(one, 0);
  openWandC(one, 100);
  keys(one, 100, "p");
  one.view(200, v);
  TEST_ASSERT_EQUAL_STRING("Effect: wand C", v.title);
  TEST_ASSERT_EQUAL_INT8(2, v.titleColour);
  TEST_ASSERT_EQUAL_UINT8(1, v.cursor);  // fire
}

void test_the_view_of_a_wand() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  r.view(200, v);
  TEST_ASSERT_EQUAL(RemoteScreen::Wand, v.screen);
  TEST_ASSERT_EQUAL_STRING("Wand C", v.title);
  TEST_ASSERT_EQUAL_INT8(2, v.titleColour);
  TEST_ASSERT_EQUAL_INT16(75, v.titlePct);
  TEST_ASSERT_FALSE(v.wandGone);
  TEST_ASSERT_EQUAL_UINT8(6, v.rowCount);
  TEST_ASSERT_EQUAL_STRING("Effect", v.rows[0].name);
  TEST_ASSERT_EQUAL_STRING("fire", v.rows[0].value);
  TEST_ASSERT_EQUAL_STRING("Together", v.rows[1].name);
  TEST_ASSERT_EQUAL_STRING("no", v.rows[1].value);
  TEST_ASSERT_EQUAL_STRING("Colour", v.rows[2].name);
  TEST_ASSERT_EQUAL_STRING("yellow", v.rows[2].value);
  TEST_ASSERT_EQUAL_INT8(2, v.rows[2].colour);
  TEST_ASSERT_EQUAL_STRING("Star", v.rows[3].name);
  TEST_ASSERT_EQUAL_STRING("as effect", v.rows[3].value);
  TEST_ASSERT_EQUAL_STRING("Find it", v.rows[4].name);
  TEST_ASSERT_EQUAL_STRING("", v.rows[4].value);
  TEST_ASSERT_EQUAL_STRING("Name", v.rows[5].name);
  TEST_ASSERT_EQUAL_STRING("C", v.rows[5].value);
}

void test_the_view_of_the_letter_screen() {
  RemoteModel r;
  three(r, 0);
  openWandC(r, 100);
  keys(r, 100, "dddddp");  // Name
  r.view(200, v);
  TEST_ASSERT_EQUAL(RemoteScreen::Name, v.screen);
  TEST_ASSERT_EQUAL_STRING("Letter for wand C", v.title);
  TEST_ASSERT_EQUAL_CHAR('C', v.letter);
  keys(r, 300, "d");
  r.view(400, v);
  TEST_ASSERT_EQUAL_CHAR('D', v.letter);
}

void test_the_view_says_what_was_sent_for_two_seconds() {
  RemoteModel r;
  three(r, 0);
  r.view(900, v);
  TEST_ASSERT_EQUAL_STRING("", v.sent);
  TEST_ASSERT_FALSE(v.justSent);
  keys(r, 1000, "pdp");  // Everyone together
  r.view(1000, v);
  TEST_ASSERT_EQUAL_STRING("everyone together", v.sent);
  TEST_ASSERT_TRUE(v.justSent);
  r.view(1000 + REMOTE_LAMP_SENT_MS, v);
  TEST_ASSERT_FALSE(v.justSent);
  TEST_ASSERT_EQUAL_STRING("everyone together", v.sent);
  r.view(1000 + REMOTE_FEEDBACK_MS, v);
  TEST_ASSERT_EQUAL_STRING("", v.sent);
}

// ---- the lights around the knob ----
static Rgb ring[RING_LIGHTS];
// A view with `n` wands that are heard and well, in palette colours 0, 1, 2, ...
static RemoteView wandsOnRing(uint8_t n) {
  RemoteView w = RemoteView();
  w.wandCount = n;
  for (uint8_t i = 0; i < n; i++) {
    w.wands[i].colour = i;
    w.wands[i].pct = 90;
  }
  return w;
}
static void assertLight(Rgb want, uint8_t i) {
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(want.r, ring[i].r, "red");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(want.g, ring[i].g, "green");
  TEST_ASSERT_EQUAL_UINT8_MESSAGE(want.b, ring[i].b, "blue");
}
static const Rgb OFF = {0, 0, 0};
static const Rgb RED = {RING_LEVEL, 0, 0};
static const Rgb WHITE = {RING_LEVEL, RING_LEVEL, RING_LEVEL};

void test_three_wands_get_four_lights_each_in_their_colour() {
  remoteRing(wandsOnRing(3), 0, ring);
  for (uint8_t i = 0; i < RING_LIGHTS; i++) assertLight(dim(paletteColour(i / 4), RING_LEVEL), i);
}

void test_six_wands_get_two_lights_each() {
  remoteRing(wandsOnRing(6), 0, ring);
  for (uint8_t i = 0; i < RING_LIGHTS; i++) assertLight(dim(paletteColour(i / 2), RING_LEVEL), i);
}

void test_five_wands_leave_the_last_lights_dark() {
  remoteRing(wandsOnRing(5), 0, ring);
  assertLight(dim(paletteColour(4), RING_LEVEL), 9);
  assertLight(OFF, 10);
  assertLight(OFF, 11);
}

void test_a_lost_wands_share_blinks_red() {
  RemoteView w = wandsOnRing(3);
  w.wands[1].lost = true;
  remoteRing(w, 0, ring);
  for (uint8_t i = 4; i < 8; i++) assertLight(RED, i);
  assertLight(dim(paletteColour(0), RING_LEVEL), 3);  // her sisters are untouched
  assertLight(dim(paletteColour(2), RING_LEVEL), 8);
  remoteRing(w, RING_BLINK_MS, ring);
  for (uint8_t i = 4; i < 8; i++) assertLight(OFF, i);
  remoteRing(w, 2 * RING_BLINK_MS, ring);
  assertLight(RED, 4);
}

void test_a_low_cell_makes_the_first_light_of_the_share_red() {
  RemoteView w = wandsOnRing(3);
  w.wands[2].low = true;
  remoteRing(w, 700, ring);
  assertLight(RED, 8);
  for (uint8_t i = 9; i < 12; i++) assertLight(dim(paletteColour(2), RING_LEVEL), i);
}

void test_no_wand_one_white_light_goes_round() {
  remoteRing(wandsOnRing(0), 0, ring);
  assertLight(WHITE, 0);
  for (uint8_t i = 1; i < RING_LIGHTS; i++) assertLight(OFF, i);
  remoteRing(wandsOnRing(0), RING_STEP_MS, ring);
  assertLight(OFF, 0);
  assertLight(WHITE, 1);
  remoteRing(wandsOnRing(0), 12 * RING_STEP_MS, ring);
  assertLight(WHITE, 0);
}

void test_all_white_for_a_moment_when_something_is_sent() {
  RemoteView w = wandsOnRing(3);
  w.justSent = true;
  remoteRing(w, 0, ring);
  for (uint8_t i = 0; i < RING_LIGHTS; i++) assertLight(WHITE, i);
}

void test_dim_is_half_and_dark_is_off() {
  RemoteView w = wandsOnRing(3);
  w.light = LIGHT_DIM;
  remoteRing(w, 0, ring);
  assertLight(dim(paletteColour(0), RING_LEVEL / 2), 0);
  w.light = LIGHT_DARK;
  w.justSent = true;  // not even then
  w.wands[1].lost = true;
  remoteRing(w, 0, ring);
  for (uint8_t i = 0; i < RING_LIGHTS; i++) assertLight(OFF, i);
}

// ---- the three buttons of the M5Stack ----

void test_on_home_the_left_button_puts_everyone_together() {
  RemoteModel r;
  three(r, 1000);
  sentCount = 0;
  r.key(RemoteKey::ButtonA, 1000);
  run(r, 1000, 1500);
  TEST_ASSERT_EQUAL(REPEATS, commands(Cmd::Together));
  TEST_ASSERT_EQUAL_MEMORY(ALL, lastCommand()->target, 6);
  RemoteView v;
  r.view(1500, v);
  TEST_ASSERT_EQUAL_STRING("everyone together", v.sent);
  TEST_ASSERT_TRUE(r.onHome());
}

void test_on_home_the_middle_button_starts_the_show() {
  RemoteModel r;
  three(r, 1000);
  sentCount = 0;
  r.key(RemoteKey::ButtonB, 1000);
  run(r, 1000, 1500);
  TEST_ASSERT_EQUAL(REPEATS, commands(Cmd::Show));
  TEST_ASSERT_EQUAL_MEMORY(ALL, lastCommand()->target, 6);
  RemoteView v;
  r.view(1500, v);
  TEST_ASSERT_EQUAL_STRING("the show!", v.sent);
  TEST_ASSERT_TRUE(r.onHome());
}

void test_on_home_the_right_button_sends_the_next_effect_to_all() {
  RemoteModel r;
  three(r, 1000);  // the wands that are together show snow, effect 5
  sentCount = 0;
  r.key(RemoteKey::ButtonC, 1000);
  run(r, 1000, 1500);
  TEST_ASSERT_EQUAL(REPEATS, commands(Cmd::SetEffect));
  TEST_ASSERT_EQUAL(6, lastCommand()->arg);
  TEST_ASSERT_EQUAL_MEMORY(ALL, lastCommand()->target, 6);
  RemoteView v;
  r.view(1500, v);
  char expected[REMOTE_LINE];
  snprintf(expected, sizeof expected, "%s: all wands", effectName(6));
  TEST_ASSERT_EQUAL_STRING(expected, v.sent);
  TEST_ASSERT_TRUE(r.onHome());
}

void test_the_effect_after_the_last_is_the_first() {
  RemoteModel r;
  r.onHeartbeat(W1, hb('A', (uint8_t)(EFFECT_COUNT - 1), false, 90), 1000);
  sentCount = 0;
  r.key(RemoteKey::ButtonC, 1000);
  run(r, 1000, 1500);
  TEST_ASSERT_EQUAL(0, lastCommand()->arg);
}

// The wands say twice a second what they show, so a second press can come
// before they have said the new effect.
void test_two_quick_presses_on_the_right_button_step_two_effects() {
  RemoteModel r;
  three(r, 1000);
  sentCount = 0;
  r.key(RemoteKey::ButtonC, 1000);
  run(r, 1000, 1190);
  r.key(RemoteKey::ButtonC, 1200);
  run(r, 1200, 1700);
  TEST_ASSERT_EQUAL(7, lastCommand()->arg);
}

void test_a_later_press_on_the_right_button_steps_from_what_the_wands_show() {
  RemoteModel r;
  three(r, 1000);
  sentCount = 0;
  r.key(RemoteKey::ButtonC, 1000);
  run(r, 1000, 1500);
  // A child pressed her button meanwhile: the wands are at effect 9.
  r.onHeartbeat(W2, hb('A', 9, false, 92), 5000);
  r.onHeartbeat(W3, hb('B', 9, false, 88), 5000);
  r.key(RemoteKey::ButtonC, 5000);
  run(r, 5000, 5500);
  TEST_ASSERT_EQUAL(10, lastCommand()->arg);
}

void test_off_the_home_screen_the_buttons_go_back_go_home_and_choose() {
  RemoteModel r;
  three(r, 1000);
  sentCount = 0;
  RemoteView v;
  keys(r, 1000, "p");  // the menu, on "Effect"
  r.key(RemoteKey::ButtonC, 1000);
  r.view(1000, v);
  TEST_ASSERT_EQUAL((int)RemoteScreen::Effects, (int)v.screen);
  r.key(RemoteKey::ButtonA, 1000);
  r.view(1000, v);
  TEST_ASSERT_EQUAL((int)RemoteScreen::Menu, (int)v.screen);
  keys(r, 1000, "p");  // the effect list again
  r.key(RemoteKey::ButtonB, 1000);
  TEST_ASSERT_TRUE(r.onHome());
  run(r, 1000, 1500);
  TEST_ASSERT_EQUAL(0, commands(Cmd::SetEffect) + commands(Cmd::Show) + commands(Cmd::Together));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_home_says_in_words_what_each_wand_is_doing_in_letter_order);
  RUN_TEST(test_a_wand_without_a_name_shows_the_end_of_its_address_after_the_named_ones);
  RUN_TEST(test_a_wand_not_heard_for_ten_seconds_is_lost);
  RUN_TEST(test_a_low_battery_blinks);
  RUN_TEST(test_press_opens_the_menu_and_it_scrolls);
  RUN_TEST(test_left_goes_back_one_level_and_a_long_press_goes_home);
  RUN_TEST(test_thirty_seconds_without_a_key_goes_home);
  RUN_TEST(test_an_effect_for_all_is_sent_three_times_and_said_for_two_seconds);
  RUN_TEST(test_everyone_together_and_the_show);
  RUN_TEST(test_light_and_auto_change_step_and_go_out_with_the_state);
  RUN_TEST(test_the_state_goes_out_once_a_second);
  RUN_TEST(test_a_remote_on_which_nothing_was_chosen_sends_no_state);
  RUN_TEST(test_a_restarted_remote_takes_light_and_auto_change_from_the_wands);
  RUN_TEST(test_a_wand_that_knows_nothing_heard_first_does_not_reset_her_sisters);
  RUN_TEST(test_wands_that_come_into_range_later_are_followed_too);
  RUN_TEST(test_what_the_parent_chose_is_not_changed_by_what_a_wand_says);
  RUN_TEST(test_a_choice_made_before_any_wand_was_heard_stands);
  RUN_TEST(test_a_wands_own_screen);
  RUN_TEST(test_an_effect_for_one_wand_goes_to_that_wand_only);
  RUN_TEST(test_together_colour_and_find_for_one_wand);
  RUN_TEST(test_the_stars_colour_for_one_wand);
  RUN_TEST(test_the_colour_after_the_last_is_the_first);
  RUN_TEST(test_naming_a_wand);
  RUN_TEST(test_a_wand_without_a_name_gets_its_first_letter);
  RUN_TEST(test_keys_with_no_wand_do_no_harm);
  RUN_TEST(test_more_wands_than_fit_do_no_harm);
  RUN_TEST(test_the_light_flashes_once_every_two_seconds_when_all_wands_are_heard);
  RUN_TEST(test_the_light_flashes_twice_when_a_wand_is_lost);
  RUN_TEST(test_the_light_flashes_twice_when_a_wands_cell_is_low);
  RUN_TEST(test_the_light_flashes_twice_while_no_wand_is_heard);
  RUN_TEST(test_the_light_stays_on_a_moment_when_something_is_sent);
  RUN_TEST(test_a_remote_takes_over_what_another_remote_says);
  RUN_TEST(test_what_another_remote_said_is_not_undone_by_a_wand);
  RUN_TEST(test_a_choice_on_this_remote_stands_for_three_seconds);
  RUN_TEST(test_a_state_that_makes_no_sense_is_ignored);
  RUN_TEST(test_the_view_has_every_wand);
  RUN_TEST(test_the_view_of_the_menu);
  RUN_TEST(test_the_view_of_the_effect_list);
  RUN_TEST(test_the_view_of_a_wand);
  RUN_TEST(test_the_view_of_the_letter_screen);
  RUN_TEST(test_the_view_says_what_was_sent_for_two_seconds);
  RUN_TEST(test_three_wands_get_four_lights_each_in_their_colour);
  RUN_TEST(test_six_wands_get_two_lights_each);
  RUN_TEST(test_five_wands_leave_the_last_lights_dark);
  RUN_TEST(test_a_lost_wands_share_blinks_red);
  RUN_TEST(test_a_low_cell_makes_the_first_light_of_the_share_red);
  RUN_TEST(test_no_wand_one_white_light_goes_round);
  RUN_TEST(test_all_white_for_a_moment_when_something_is_sent);
  RUN_TEST(test_dim_is_half_and_dark_is_off);
  RUN_TEST(test_on_home_the_left_button_puts_everyone_together);
  RUN_TEST(test_on_home_the_middle_button_starts_the_show);
  RUN_TEST(test_on_home_the_right_button_sends_the_next_effect_to_all);
  RUN_TEST(test_the_effect_after_the_last_is_the_first);
  RUN_TEST(test_two_quick_presses_on_the_right_button_step_two_effects);
  RUN_TEST(test_a_later_press_on_the_right_button_steps_from_what_the_wands_show);
  RUN_TEST(test_off_the_home_screen_the_buttons_go_back_go_home_and_choose);
  return UNITY_END();
}

#include <unity.h>

#include <cstring>
#include <initializer_list>

#include "config.h"
#include "signs.h"
#include "wand.h"

void setUp() {}
void tearDown() {}

static const uint8_t MAC[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64};
static const uint8_t SISTER[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x99};
static const uint8_t REMOTE[6] = {0xCC, 0x50, 0xE3, 0x2B, 0x4F, 0x2C};
static const uint8_t EVERYONE[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const Motion STILL = {1.0f, 0.0f, 0.0f, false};

static WandOutputs out;  // big: keep it off the stack
static bool sawChange;
static Message sent[64];
static int sentCount;

// One frame.
static void frame(Wand& w, uint32_t now, bool down, int32_t mv = -1, const Received* rx = nullptr, uint8_t rxCount = 0,
                  Motion m = STILL) {
  w.tick({now, down, m, mv, rx, rxCount}, out);
  if (out.settingsChanged) sawChange = true;
  for (uint8_t i = 0; i < out.txCount && sentCount < 64; i++) sent[sentCount++] = out.tx[i];
}
// Frames every 16 ms for `ms`; a battery reading goes with the first one.
static void step(Wand& w, uint32_t& now, bool down, uint32_t ms, int32_t mv = -1) {
  for (uint32_t end = now + ms; now < end; now += 16) {
    frame(w, now, down, mv);
    mv = -1;
  }
}
static void press(Wand& w, uint32_t& now, uint32_t holdMs) {
  step(w, now, false, 100);
  step(w, now, true, holdMs);
  step(w, now, false, 100);
}
static void fresh() {
  sawChange = false;
  sentCount = 0;
}
static bool onlyWhiteRings() {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = out.frame.at(x, y);
      if (!(p == (Rgb{0, 0, 0})) && !(p == (Rgb{255, 255, 255}))) return false;
    }
  return true;
}
static bool allBlack() {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (!(out.frame.at(x, y) == (Rgb{0, 0, 0}))) return false;
  return true;
}
static Received heartbeatFrom(const uint8_t from[6], uint32_t clock, uint8_t effect, uint16_t change, bool solo = false) {
  Received r = {};
  memcpy(r.from, from, 6);
  r.msg.type = MsgType::Heartbeat;
  r.msg.heartbeat = {solo, clock, effect, change, 100, 0, 0};
  return r;
}
static Received commandFrom(uint16_t id, const uint8_t target[6], Cmd cmd, uint8_t arg = 0) {
  Received r = {};
  memcpy(r.from, REMOTE, 6);
  r.msg.type = MsgType::Command;
  r.msg.command.id = id;
  memcpy(r.msg.command.target, target, 6);
  r.msg.command.cmd = cmd;
  r.msg.command.arg = arg;
  return r;
}

// ---- alone ----

void test_starts_in_the_saved_effect_and_mode() {
  Wand w({3, true, 5, true}, MAC);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect);
  TEST_ASSERT_TRUE(w.settings().solo);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().colourIndex);
}

void test_out_of_range_settings_fall_back() {
  Wand w({200, false, 99, true}, MAC);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
  TEST_ASSERT_EQUAL_UINT8(defaultColourIndex(MAC), w.settings().colourIndex);
  TEST_ASSERT_FALSE(w.settings().colourChosen);
}

void test_short_press_goes_to_the_next_effect_and_wraps() {
  fresh();
  Wand w({10, false, 0, true}, MAC);
  uint32_t now = 0;
  press(w, now, 200);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
  TEST_ASSERT_TRUE(sawChange);
}

void test_long_press_switches_mode_and_shows_the_sign_for_a_second() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100);
  step(w, now, true, 900);  // the long press fires about 830 ms in
  TEST_ASSERT_TRUE(w.settings().solo);
  TEST_ASSERT_TRUE(sawChange);
  TEST_ASSERT_TRUE(onlyWhiteRings());
  step(w, now, false, 1100);
  TEST_ASSERT_FALSE(onlyWhiteRings());  // the rainbow is back
  step(w, now, true, 900);
  TEST_ASSERT_FALSE(w.settings().solo);
  TEST_ASSERT_TRUE(onlyWhiteRings());
}

void test_holding_at_switch_on_picks_a_colour() {
  fresh();
  Wand w({2, false, 0, false}, MAC);
  uint32_t now = 0;
  step(w, now, true, 500);
  TEST_ASSERT_TRUE(out.frame.at(3, 10) == paletteColour(0));
  step(w, now, true, 2000);  // 2.5 s in
  TEST_ASSERT_TRUE(out.frame.at(3, 10) == paletteColour(2));
  TEST_ASSERT_EQUAL_UINT8(paletteColour(2).r, out.star.led[0].r);
  step(w, now, false, 100);
  TEST_ASSERT_EQUAL_UINT8(2, w.settings().colourIndex);
  TEST_ASSERT_TRUE(w.settings().colourChosen);
  TEST_ASSERT_TRUE(sawChange);
  TEST_ASSERT_EQUAL_UINT8(2, w.settings().effect);
}

// Rainbow leaves the star alone, so it shows the glow the wand hands every effect.
void test_star_glows_in_the_own_colour() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 700, 3900);
  TEST_ASSERT_UINT8_WITHIN(1, 128, out.star.led[3].r);
  TEST_ASSERT_EQUAL_UINT8(0, out.star.led[3].g);
  TEST_ASSERT_EQUAL_UINT8(0, out.star.led[3].w);
}

void test_low_battery_dims_then_blinks_the_star_red() {
  Wand w({0, false, 3, true}, MAC);  // a green wand
  uint32_t now = 0;
  step(w, now, false, 700, 3900);  // past the fade-in
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_NORMAL, out.brightness);
  step(w, now, false, 100, 3350);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_LOW, out.brightness);
  TEST_ASSERT_TRUE(out.star.led[0].g > 100);
  frame(w, 5200, false, 3250);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_LOW, out.brightness);
  for (const Rgbw& l : out.star.led) TEST_ASSERT_TRUE(l.r == 255 && l.g == 0 && l.b == 0 && l.w == 0);
  frame(w, 5700, false);
  for (const Rgbw& l : out.star.led) TEST_ASSERT_TRUE(l.r == 0 && l.g == 0 && l.b == 0 && l.w == 0);
}

void test_dark_blanks_the_panel_and_ignores_the_button() {
  fresh();
  Wand w({1, false, 0, true}, MAC);
  frame(w, 1050, false, 3150);
  TEST_ASSERT_TRUE(allBlack());
  TEST_ASSERT_EQUAL_UINT8(40, out.star.led[0].r);
  for (int i = 1; i < STAR_LEDS; i++) TEST_ASSERT_EQUAL_UINT8(0, out.star.led[i].r);
  frame(w, 1500, false);
  TEST_ASSERT_EQUAL_UINT8(0, out.star.led[0].r);
  uint32_t now = 2000;
  press(w, now, 200);
  press(w, now, 1000);
  TEST_ASSERT_EQUAL_UINT8(1, w.settings().effect);
  TEST_ASSERT_FALSE(w.settings().solo);
  TEST_ASSERT_FALSE(sawChange);
  step(w, now, false, 100, 4000);  // the cell recovers a little once the load is gone
  TEST_ASSERT_TRUE(allBlack());
}

void test_no_cell_means_no_battery_trouble() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100, 150);  // running from USB: the pin reads next to nothing
  TEST_ASSERT_FALSE(allBlack());
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_NORMAL, out.brightness);
}

// ---- with the others ----

void test_sends_a_heartbeat_twice_a_second() {
  fresh();
  Wand w({2, false, 4, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 2000, 3650);
  int beats = 0;
  for (int i = 0; i < sentCount; i++) beats += sent[i].type == MsgType::Heartbeat;
  TEST_ASSERT_INT_WITHIN(1, 4, beats);
  TEST_ASSERT_EQUAL_UINT8(2, sent[1].heartbeat.effect);
  TEST_ASSERT_FALSE(sent[1].heartbeat.solo);
  TEST_ASSERT_EQUAL_UINT8(30, sent[1].heartbeat.batteryPct);  // 3650 mV on the cell's curve
  TEST_ASSERT_EQUAL_UINT8(4, sent[1].heartbeat.colourIndex);
}

void test_a_press_is_announced_at_once() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 600);
  fresh();
  step(w, now, true, 100);
  step(w, now, false, 64);  // released: the short press fires within these frames
  TEST_ASSERT_TRUE(sentCount >= 1);
  TEST_ASSERT_EQUAL_UINT8(1, sent[sentCount - 1].heartbeat.effect);
  TEST_ASSERT_EQUAL_UINT16(1, sent[sentCount - 1].heartbeat.change);
}

void test_follows_a_sisters_effect_change_and_saves_it() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = heartbeatFrom(SISTER, 50000, 3, 1);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect);
  TEST_ASSERT_TRUE(sawChange);
  TEST_ASSERT_EQUAL_UINT8(2, w.wandCount(32));
}

void test_a_solo_wand_does_not_follow() {
  Wand w({0, true, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = heartbeatFrom(SISTER, 50000, 3, 1);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
}

void test_an_effect_number_this_wand_does_not_have_is_ignored() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = heartbeatFrom(SISTER, 50000, 77, 9);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
}

void test_a_raise_shows_a_pulse_and_sends_it_three_times() {
  fresh();
  Wand w({3, false, 0, true}, MAC);  // sparkle, still: dark, so the pulse stands out
  uint32_t now = 0;
  step(w, now, false, 600);
  fresh();
  frame(w, now, false, -1, nullptr, 0, {1.0f, 0.0f, 0.0f, true});
  now += 16;
  step(w, now, false, 200);
  int pulses = 0;
  uint16_t id = 0;
  for (int i = 0; i < sentCount; i++)
    if (sent[i].type == MsgType::Pulse) {
      if (pulses) TEST_ASSERT_EQUAL_UINT16(id, sent[i].pulse.id);
      id = sent[i].pulse.id;
      pulses++;
      TEST_ASSERT_TRUE(sent[i].pulse.colour == paletteColour(0));
    }
  TEST_ASSERT_EQUAL_INT(REPEATS, pulses);
  bool red = false;
  for (uint8_t y = 0; y < ALONG; y++) red |= out.frame.at(0, y).r > 150;
  TEST_ASSERT_TRUE(red);
}

void test_a_sisters_pulse_shows_once_in_her_colour_even_when_solo() {
  Wand w({3, true, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 600);
  Received r = {};
  memcpy(r.from, SISTER, 6);
  r.msg.type = MsgType::Pulse;
  r.msg.pulse = {42, {0, 0, 255}};
  frame(w, now, false, -1, &r, 1);
  frame(w, now + 30, false, -1, &r, 1);  // the repeats
  frame(w, now + 60, false, -1, &r, 1);
  frame(w, now + 200, false);
  bool blue = false;
  for (uint8_t y = 0; y < ALONG; y++) blue |= out.frame.at(0, y).b > 150;
  TEST_ASSERT_TRUE(blue);
  // Had the repeats started pulses of their own, one would still be running now.
  frame(w, now + PULSE_TRAVEL_MS + PULSE_FLASH_MS + 20, false);
  blue = false;
  for (uint8_t y = 0; y < ALONG; y++) blue |= out.frame.at(0, y).b > 150;
  TEST_ASSERT_FALSE(blue);
}

// ---- the remote ----

static bool isSnow(const Frame& f);
static bool isPassItOn(const Frame& f);

static Received stateFrom(uint8_t light, uint8_t autoMinutes) {
  Received r = {};
  memcpy(r.from, REMOTE, 6);
  r.msg.type = MsgType::State;
  r.msg.state = {light, autoMinutes};
  return r;
}
static Heartbeat lastHeartbeat() {
  Heartbeat hb = {};
  for (int i = 0; i < sentCount; i++)
    if (sent[i].type == MsgType::Heartbeat) hb = sent[i].heartbeat;
  return hb;
}

void test_remote_set_effect_counts_once_for_three_copies() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = commandFrom(9, EVERYONE, Cmd::SetEffect, 7);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(7, w.settings().effect);
  uint32_t now = 32;
  press(w, now, 200);  // the child presses on: effect 8
  frame(w, now, false, -1, &r, 1);  // a late copy of the command does not put it back
  TEST_ASSERT_EQUAL_UINT8(8, w.settings().effect);
}

void test_remote_set_effect_for_all_reaches_a_solo_wand_and_leaves_it_solo() {
  Wand w({0, true, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = commandFrom(9, EVERYONE, Cmd::SetEffect, 5);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  TEST_ASSERT_TRUE(w.settings().solo);
}

// Otherwise her sisters would follow her.
void test_remote_set_effect_for_one_wand_makes_it_solo() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received other = commandFrom(9, SISTER, Cmd::SetEffect, 5);
  frame(w, 16, false, -1, &other, 1);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
  TEST_ASSERT_FALSE(w.settings().solo);
  const Received mine = commandFrom(10, MAC, Cmd::SetEffect, 5);
  frame(w, 32, false, -1, &mine, 1);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  TEST_ASSERT_TRUE(w.settings().solo);
  TEST_ASSERT_TRUE(sawChange);
  frame(w, 48, false);
  TEST_ASSERT_TRUE(lastHeartbeat().solo);
}

void test_remote_set_effect_with_a_number_this_wand_does_not_have_is_ignored() {
  Wand w({3, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = commandFrom(9, EVERYONE, Cmd::SetEffect, EFFECT_COUNT);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect);
}

void test_remote_set_solo_both_ways() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  Received r = commandFrom(1, MAC, Cmd::SetSolo, 1);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_TRUE(w.settings().solo);
  r = commandFrom(2, MAC, Cmd::SetSolo, 0);
  frame(w, 32, false, -1, &r, 1);
  TEST_ASSERT_FALSE(w.settings().solo);
  r = commandFrom(3, MAC, Cmd::SetSolo, 7);  // nonsense
  frame(w, 48, false, -1, &r, 1);
  TEST_ASSERT_FALSE(w.settings().solo);
}

void test_remote_set_colour_is_saved_and_told() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  frame(w, now, false);
  Received r = commandFrom(1, MAC, Cmd::SetColour, 6);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(6, w.settings().colourIndex);
  TEST_ASSERT_TRUE(w.settings().colourChosen);
  TEST_ASSERT_TRUE(sawChange);
  r = commandFrom(2, MAC, Cmd::SetColour, PALETTE_SIZE);  // not a colour
  frame(w, 32, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(6, w.settings().colourIndex);
  now = 48;
  step(w, now, false, 600);
  TEST_ASSERT_EQUAL_UINT8(6, lastHeartbeat().colourIndex);
}

void test_remote_set_name_is_saved_and_told() {
  fresh();
  Wand w({0, false, 0, true, 0}, MAC);
  uint32_t now = 0;
  step(w, now, false, 600);
  TEST_ASSERT_EQUAL_CHAR(0, lastHeartbeat().name);
  Received r = commandFrom(1, MAC, Cmd::SetName, 'K');
  frame(w, now, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_CHAR('K', w.settings().name);
  TEST_ASSERT_TRUE(sawChange);
  for (uint8_t bad : {(uint8_t)'k', (uint8_t)'1', (uint8_t)0, (uint8_t)200}) {
    r = commandFrom((uint16_t)(2 + bad), MAC, Cmd::SetName, bad);
    now += 16;
    frame(w, now, false, -1, &r, 1);
    TEST_ASSERT_EQUAL_CHAR('K', w.settings().name);
  }
  step(w, now, false, 600);
  TEST_ASSERT_EQUAL_CHAR('K', lastHeartbeat().name);
}

void test_a_saved_name_that_is_not_a_letter_is_no_name() {
  Wand w({0, false, 0, true, 'x'}, MAC);
  TEST_ASSERT_EQUAL_CHAR(0, w.settings().name);
  Wand v({0, false, 0, true, 'Q'}, MAC);
  TEST_ASSERT_EQUAL_CHAR('Q', v.settings().name);
}

void test_remote_state_sets_the_light() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false, 3900);
  Received r = stateFrom(LIGHT_DIM, 0);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_REMOTE_DIM, out.brightness);
  r = stateFrom(LIGHT_DARK, 0);
  frame(w, 32, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  r = stateFrom(LIGHT_NORMAL, 0);
  frame(w, 48, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_NORMAL, out.brightness);
}

// The remote switched off, lost or out of range.
void test_a_wand_returns_to_normal_light_a_minute_after_the_remote_went_quiet() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  frame(w, now, false, 3900);
  const Received r = stateFrom(LIGHT_DARK, 2);
  for (int i = 0; i < 5; i++) {  // the remote is there for five seconds
    now += 1000;
    frame(w, now, false, -1, &r, 1);
  }
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  frame(w, now + STATE_TIMEOUT_MS - 100, false);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  now += STATE_TIMEOUT_MS + 100;
  step(w, now, false, 600);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_NORMAL, out.brightness);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_NORMAL, lastHeartbeat().light);
  TEST_ASSERT_EQUAL_UINT8(2, lastHeartbeat().autoMinutes);  // automatic change is harmless and stays
}

// ---- automatic change ----

// The effect a wand alone should show at clock `ms` with a change every minute.
static uint8_t effectOfTheMinute(uint32_t ms) { return (uint8_t)((ms / 60000) % EFFECT_COUNT); }

// Frames every 16 ms up to `until`, with the remote's State once a second:
// time has to pass as it does on a wand, a leap of the clock is not a new minute.
static void runWithState(Wand& w, uint32_t& now, uint32_t until, uint8_t autoMinutes) {
  const Received on = stateFrom(LIGHT_NORMAL, autoMinutes);
  for (; now < until; now += 16) frame(w, now, false, -1, &on, now % 1000 < 16 ? 1 : 0);
}

void test_automatic_change_takes_the_effect_from_the_clock() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 20000);
  runWithState(w, now, 25000, 1);
  TEST_ASSERT_EQUAL_UINT8(4, w.settings().effect);  // not at once: only when a new minute begins
  runWithState(w, now, 59900, 1);
  TEST_ASSERT_EQUAL_UINT8(4, w.settings().effect);
  runWithState(w, now, 60050, 1);
  TEST_ASSERT_EQUAL_UINT8(effectOfTheMinute(60050), w.settings().effect);
  runWithState(w, now, 180050, 1);
  TEST_ASSERT_EQUAL_UINT8(effectOfTheMinute(180050), w.settings().effect);
}

void test_the_button_still_works_during_automatic_change() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  runWithState(w, now, 60100, 1);
  TEST_ASSERT_EQUAL_UINT8(1, w.settings().effect);  // the effect of minute 1
  press(w, now, 200);
  TEST_ASSERT_EQUAL_UINT8(2, w.settings().effect);  // at once
  press(w, now, 200);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect);
  runWithState(w, now, 119900, 1);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect);  // and it stays until the minute is over
  runWithState(w, now, 120050, 1);
  TEST_ASSERT_EQUAL_UINT8(effectOfTheMinute(120050), w.settings().effect);
}

void test_automatic_change_stops_when_switched_off() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  runWithState(w, now, 2000, 1);
  runWithState(w, now, 125000, 0);
  step(w, now, false, 70000);  // and with the remote gone
  TEST_ASSERT_EQUAL_UINT8(4, w.settings().effect);
}

// After the lights were off for a while the clock has leapt: the wand does not
// take that for the turn of a minute.
void test_a_leap_of_the_clock_is_not_a_new_minute() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  runWithState(w, now, 30000, 1);
  now = 65000;  // the board stood still for half a minute
  runWithState(w, now, 70000, 1);
  TEST_ASSERT_EQUAL_UINT8(4, w.settings().effect);
  runWithState(w, now, 120050, 1);
  TEST_ASSERT_EQUAL_UINT8(effectOfTheMinute(120050), w.settings().effect);  // the next real one counts
}

// Two wands that are together are told the effect of the minute by the clock
// they share, so they agree without sending each other anything.
void test_two_wands_change_to_the_same_effect_at_the_same_moment() {
  Wand a({4, false, 0, true}, MAC), b({4, false, 0, true}, SISTER);
  const Received on = stateFrom(LIGHT_NORMAL, 2);
  static WandOutputs oa, ob;
  for (uint32_t now = 0; now <= 250000; now += 50) {
    a.tick({now, false, STILL, -1, now % 1000 == 0 ? &on : nullptr, (uint8_t)(now % 1000 == 0 ? 1 : 0)}, oa);
    b.tick({now, false, STILL, -1, now % 1000 == 0 ? &on : nullptr, (uint8_t)(now % 1000 == 0 ? 1 : 0)}, ob);
    TEST_ASSERT_EQUAL_UINT8(a.settings().effect, b.settings().effect);
  }
  TEST_ASSERT_EQUAL_UINT8((250000 / 120000) % EFFECT_COUNT, a.settings().effect);
}

// The radio between two wands: what each sent in its last frame, the other hears in the next.
struct Pair {
  Wand a, b;
  WandOutputs oa, ob;
  Received toA[4], toB[4];
  uint8_t nA = 0, nB = 0;
  bool bOn = true;  // false: wand B is still switched off
  Pair(uint8_t effect) : a({effect, false, 0, true}, MAC), b({effect, false, 0, true}, SISTER) {}
  // `extraA` is heard by wand A only (a message from the remote that B missed).
  void tick(uint32_t now, bool downA = false, const Received* extraA = nullptr, const Received* extraBoth = nullptr) {
    if (extraA && nA < 4) toA[nA++] = *extraA;
    if (extraBoth && nA < 4) toA[nA++] = *extraBoth;
    if (extraBoth && nB < 4) toB[nB++] = *extraBoth;
    a.tick({now, downA, STILL, -1, toA, nA}, oa);
    if (bOn) b.tick({now, false, STILL, -1, toB, nB}, ob);
    else ob.txCount = 0;
    nA = nB = 0;
    for (uint8_t i = 0; i < ob.txCount && nA < 3; i++) {
      memcpy(toA[nA].from, SISTER, 6);
      toA[nA++].msg = ob.tx[i];
    }
    for (uint8_t i = 0; i < oa.txCount && nB < 3; i++) {
      memcpy(toB[nB].from, MAC, 6);
      toB[nB++].msg = oa.tx[i];
    }
  }
};
static Pair* pairOf(uint8_t effect) {
  static Pair* p = nullptr;  // big: not on the stack
  delete p;
  p = new Pair(effect);
  return p;
}

// An effect for all that only one wand heard still reaches her sister.
void test_an_effect_from_the_remote_that_one_wand_missed_reaches_it_through_its_sister() {
  Pair& p = *pairOf(4);
  uint32_t now = 0;
  for (; now < 3000; now += 16) p.tick(now);
  const Received r = commandFrom(1, EVERYONE, Cmd::SetEffect, 8);
  p.tick(now, false, &r);
  for (uint32_t end = now + 1000; now < end; now += 16) p.tick(now);
  TEST_ASSERT_EQUAL_UINT8(8, p.a.settings().effect);
  TEST_ASSERT_EQUAL_UINT8(8, p.b.settings().effect);
}

// The list on the remote opens on the effect that is running; choosing it must
// not make the wands start it again from black.
static uint32_t lightOf(const Frame& f) {
  uint32_t sum = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) sum += f.at(x, y).r + f.at(x, y).g + f.at(x, y).b;
  return sum;
}

void test_choosing_the_effect_that_is_already_running_changes_nothing() {
  Wand w({1, false, 0, true}, MAC);  // fire: started again it is black for a moment
  fresh();
  uint32_t now = 0;
  step(w, now, false, 3000);
  uint32_t least = lightOf(out.frame);
  for (uint32_t end = now + 1000; now < end; now += 16) {
    frame(w, now, false);
    if (lightOf(out.frame) < least) least = lightOf(out.frame);
  }
  TEST_ASSERT_TRUE(least > 5000);
  sawChange = false;
  const Received r = commandFrom(1, EVERYONE, Cmd::SetEffect, 1);
  frame(w, now, false, -1, &r, 1);
  for (uint32_t end = now + 500; now < end; now += 16) {
    frame(w, now, false);
    TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
    TEST_ASSERT_TRUE(lightOf(out.frame) > least / 2);  // the fire burns on
  }
  TEST_ASSERT_FALSE(sawChange);
  // For this wand alone it still leaves the group, and that is saved.
  const Received one = commandFrom(2, MAC, Cmd::SetEffect, 1);
  frame(w, now, false, -1, &one, 1);
  TEST_ASSERT_TRUE(w.settings().solo);
  TEST_ASSERT_TRUE(sawChange);
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
  for (uint32_t end = now + 500; now < end; now += 16) {
    frame(w, now, false);
    TEST_ASSERT_TRUE(lightOf(out.frame) > least / 2);
  }
}

// A wand that is switched on while her sisters are in minute 3 must not take
// "the effect of minute 3" and push it on them: a child may have chosen
// another since.
void test_a_wand_that_joins_late_does_not_undo_the_effect_the_group_is_on() {
  Wand w({0, false, 0, true}, MAC);
  fresh();
  uint32_t now = 0;
  const Received on = stateFrom(LIGHT_NORMAL, 1);
  frame(w, now, false, -1, &on, 1);  // the remote first
  now += 16;
  step(w, now, false, 200);
  const Received hb = heartbeatFrom(SISTER, 200000, 7, 9);  // 3 min 20 s on the clock, and effect 7 by a button
  frame(w, now, false, -1, &hb, 1);
  now += 16;
  sentCount = 0;
  step(w, now, false, 2000);
  TEST_ASSERT_EQUAL_UINT8(7, w.settings().effect);
  TEST_ASSERT_EQUAL_UINT16(9, lastHeartbeat().change);  // and it did not claim a change of its own
  // The next minute on the clock is hers too.
  step(w, now, false, 40000);
  TEST_ASSERT_EQUAL_UINT8(4, w.settings().effect);
}

// Two wands, a button press on one, then the minute: they never part for
// longer than a heartbeat takes.
void test_two_wands_that_hear_each_other_stay_on_one_effect_through_presses_and_minutes() {
  Pair& p = *pairOf(4);
  const Received on = stateFrom(LIGHT_NORMAL, 1);
  uint32_t apart = 0;
  for (uint32_t now = 0; now <= 200000; now += 16) {
    const bool down = now >= 70000 && now < 70200;  // a short press on A in minute 1
    p.tick(now, down, nullptr, now % 1000 < 16 ? &on : nullptr);
    apart = p.a.settings().effect == p.b.settings().effect ? 0 : apart + 16;
    TEST_ASSERT_TRUE(apart < 300);
    if (now == 65008) TEST_ASSERT_EQUAL_UINT8(1, p.a.settings().effect);   // minute 1
    if (now == 75008) TEST_ASSERT_EQUAL_UINT8(2, p.b.settings().effect);   // the press, heard by B
    if (now == 125008) TEST_ASSERT_EQUAL_UINT8(2, p.b.settings().effect);  // minute 2 is effect 2 anyway
    if (now == 185008) TEST_ASSERT_EQUAL_UINT8(3, p.b.settings().effect);  // minute 3
  }
}

// Another number of minutes is not "a new period": nothing changes then,
// also when the count of periods happens to go up by one (130 s is in the
// first period of five minutes and in the second of two).
void test_changing_the_minutes_of_automatic_change_changes_no_effect_by_itself() {
  Wand w({5, false, 0, true}, MAC);
  uint32_t now = 0;
  runWithState(w, now, 130000, 5);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  runWithState(w, now, 135000, 2);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  runWithState(w, now, 240050, 2);
  TEST_ASSERT_EQUAL_UINT8(2, w.settings().effect);  // 240 s: the third period of two minutes
  runWithState(w, now, 250000, 1);
  TEST_ASSERT_EQUAL_UINT8(2, w.settings().effect);
  runWithState(w, now, 300050, 1);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);  // 300 s: minute 5
}

// A wand switched on after the minute turned takes the effect her sister got
// from it, not the one her sister started with.
void test_a_wand_switched_on_later_takes_the_effect_automatic_change_gave() {
  Pair& p = *pairOf(4);
  const Received on = stateFrom(LIGHT_NORMAL, 1);
  p.bOn = false;
  uint32_t now = 0;
  for (; now < 70000; now += 16) p.tick(now, false, now % 1000 < 16 ? &on : nullptr);
  TEST_ASSERT_EQUAL_UINT8(1, p.a.settings().effect);
  p.bOn = true;
  for (; now < 72000; now += 16) p.tick(now, false, nullptr, now % 1000 < 16 ? &on : nullptr);
  TEST_ASSERT_EQUAL_UINT8(1, p.b.settings().effect);
  TEST_ASSERT_EQUAL_UINT8(1, p.a.settings().effect);
}

// A colour or a name from the remote is told back at once, so the remote's
// screen is right before the next press.
void test_a_colour_or_name_from_the_remote_is_told_back_at_once() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1100);  // a heartbeat has just gone
  fresh();
  const Received c = commandFrom(1, MAC, Cmd::SetColour, 5);
  frame(w, now, false, -1, &c, 1);
  now += 16;
  frame(w, now, false);
  TEST_ASSERT_EQUAL_UINT8(5, lastHeartbeat().colourIndex);
  fresh();
  const Received n = commandFrom(2, MAC, Cmd::SetName, 'K');
  now += 16;
  frame(w, now, false, -1, &n, 1);
  now += 16;
  frame(w, now, false);
  TEST_ASSERT_EQUAL_CHAR('K', lastHeartbeat().name);
}

// ---- the star's colour ----

static bool starIs(Rgb c, int within = 2) {
  for (const Rgbw& l : out.star.led)
    if (abs(l.r - c.r) > within || abs(l.g - c.g) > within || abs(l.b - c.b) > within || l.w != 0) return false;
  return true;
}

void test_a_star_colour_from_the_remote_is_shown_saved_and_told() {
  Wand w({0, false, 0, true}, MAC);  // a red wand on the rainbow: the star glows red at half
  uint32_t now = 0;
  step(w, now, false, 1100);
  TEST_ASSERT_TRUE(starIs({128, 0, 0}));
  fresh();
  const Received r = commandFrom(1, MAC, Cmd::SetStar, 6);  // blue
  frame(w, now, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(6, w.settings().star);
  TEST_ASSERT_TRUE(sawChange);
  now += 16;
  frame(w, now, false);
  TEST_ASSERT_EQUAL_UINT8(6, lastHeartbeat().star);  // at once, so the remote's screen is right
  // Blue, at the brightness the effect gave its star (half: about two thirds after the floor).
  const Rgb blue = paletteColour(5);
  TEST_ASSERT_TRUE(starIs(dim(blue, 172), 4));
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().colourIndex);  // the wand's own colour is not touched

  // Back to the effect's own star.
  const Received back = commandFrom(2, MAC, Cmd::SetStar, STAR_AS_EFFECT);
  now += 16;
  frame(w, now, false, -1, &back, 1);
  TEST_ASSERT_TRUE(starIs({128, 0, 0}));
}

void test_a_star_colour_that_is_no_choice_is_ignored() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 700);
  fresh();
  Received r = commandFrom(1, MAC, Cmd::SetStar, STAR_WHITE);
  frame(w, now, false, -1, &r, 1);
  r = commandFrom(2, MAC, Cmd::SetStar, STAR_CHOICES);
  now += 16;
  frame(w, now, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(STAR_WHITE, w.settings().star);
  for (const Rgbw& l : out.star.led) TEST_ASSERT_TRUE(l.r == 0 && l.g == 0 && l.b == 0 && l.w > 80);
}

void test_a_saved_star_colour_is_there_at_switch_on() {
  Settings saved = {9, false, 0, true};  // fireworks: its star is dark between the rockets
  saved.star = 4;                        // green
  Wand w(saved, MAC);
  uint32_t now = 0;
  int greens = 0, frames = 0;
  uint8_t least = 255, most = 0;
  step(w, now, false, 700);
  for (uint32_t end = now + 8000; now < end; now += 16) {
    frame(w, now, false);
    frames++;
    bool green = true;
    for (const Rgbw& l : out.star.led) {
      if (l.r > 1 || l.b != 0 || l.w != 0 || l.g < 80) green = false;
      if (l.g < least) least = l.g;
      if (l.g > most) most = l.g;
    }
    greens += green;
  }
  TEST_ASSERT_EQUAL_INT(frames, greens);  // always her colour, never out
  TEST_ASSERT_TRUE(most == 255 && least < 100);  // and it still bursts with the rockets
  // A saved value that is no choice is as the effect.
  saved.star = 77;
  Wand odd(saved, MAC);
  TEST_ASSERT_EQUAL_UINT8(STAR_AS_EFFECT, odd.settings().star);
}

void test_the_star_keeps_its_colour_while_one_effect_fades_into_the_next() {
  Settings saved = {0, false, 0, true};  // a red wand
  saved.star = 4;                        // with a green star
  Wand w(saved, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  step(w, now, true, 100);  // a short press: the next effect
  int fading = 0;
  for (uint32_t end = now + 500; now < end; now += 16) {
    frame(w, now, false);
    if (out.fadeMix == 255) continue;
    fading++;
    for (const Rgbw& l : out.fadeStar.led) TEST_ASSERT_TRUE(l.r <= 1 && l.b == 0 && l.w == 0 && l.g > 80);
    for (const Rgbw& l : out.star.led) TEST_ASSERT_TRUE(l.r <= 1 && l.b == 0 && l.w == 0 && l.g > 80);
  }
  TEST_ASSERT_TRUE(fading > 10);
}

void test_a_chosen_star_colour_does_not_hide_find_or_an_empty_cell() {
  Settings saved = {0, false, 0, true};
  saved.star = 4;
  Wand w(saved, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  const Received r = commandFrom(1, MAC, Cmd::Find);
  frame(w, now, false, -1, &r, 1);
  bool white = false;
  for (uint32_t end = now + 600; now < end; now += 16) {
    frame(w, now, false);
    if (out.star.led[0].w == 255 && out.star.led[0].g == 0) white = true;
  }
  TEST_ASSERT_TRUE(white);
  // An empty cell: the star is dark but for the red blink.
  step(w, now, false, 4000);
  step(w, now, false, 6000, 3000);
  for (const Rgbw& l : out.star.led) TEST_ASSERT_EQUAL_UINT8(0, l.g);
}

// ---- find and show ----

void test_find_blinks_the_whole_wand_white_twice_a_second_for_three_seconds() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  const Received r = commandFrom(1, MAC, Cmd::Find);
  frame(w, now, false, -1, &r, 1);
  int whites = 0;
  bool was = false;
  for (uint32_t end = now + FIND_MS - 20; now < end; now += 16) {
    frame(w, now, false);
    const bool white = out.frame.at(0, 0) == (Rgb{255, 255, 255});
    TEST_ASSERT_TRUE(white ? onlyWhiteRings() && out.frame.at(5, 20) == (Rgb{255, 255, 255}) : allBlack());
    TEST_ASSERT_EQUAL_UINT8(white ? 255 : 0, out.star.led[0].w);
    if (white && !was) whites++;
    was = white;
  }
  TEST_ASSERT_EQUAL_INT(6, whites);  // twice a second
  step(w, now, false, 100);
  TEST_ASSERT_FALSE(onlyWhiteRings());  // the rainbow again
}

// "Find it" pressed again and again must not make the blinking faster.
void test_find_pressed_again_keeps_blinking_in_step() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  bool was = false;
  uint32_t lastStart = 0, shortest = 100000, lastFind = 0;
  uint16_t id = 1;
  const uint32_t begin = now;
  for (; now < begin + 2600; now += 16) {
    const bool again = now - lastFind >= 290;
    const Received r = commandFrom(id, MAC, Cmd::Find);
    if (again) {
      lastFind = now;
      id++;
    }
    frame(w, now, false, -1, &r, again ? 1 : 0);
    const bool white = out.frame.at(0, 0) == (Rgb{255, 255, 255});
    if (white && !was) {
      if (lastStart && now - lastStart < shortest) shortest = now - lastStart;
      lastStart = now;
    }
    was = white;
  }
  TEST_ASSERT_TRUE(shortest >= FIND_BLINK_MS - 20);
  // It blinks on for three seconds after the last press, then stops.
  step(w, now, false, lastFind + FIND_MS - 100 - now);
  TEST_ASSERT_TRUE(onlyWhiteRings());
  step(w, now, false, 200);
  TEST_ASSERT_FALSE(onlyWhiteRings());
}

// "Dark" from the remote would hide the very blinking that is asked for.
void test_find_is_seen_even_when_the_light_is_set_to_dark() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  Received r = stateFrom(LIGHT_DARK, 0);
  frame(w, now, false, -1, &r, 1);
  now += 16;
  step(w, now, false, 100);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  r = commandFrom(1, MAC, Cmd::Find);
  frame(w, now, false, -1, &r, 1);
  now += 16;
  step(w, now, false, FIND_MS - 100);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_REMOTE_DIM, out.brightness);
  step(w, now, false, 200);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);  // and dark again after
}

void test_the_button_still_works_while_the_wand_is_being_found() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  const Received r = commandFrom(1, MAC, Cmd::Find);
  frame(w, now, false, -1, &r, 1);
  now += 16;
  press(w, now, 200);
  TEST_ASSERT_EQUAL_UINT8(1, w.settings().effect);
}

void test_the_show_lasts_ten_seconds_and_the_button_works_during_it() {
  Wand w({4, false, 0, true}, MAC);  // pass it on: red in every pixel
  uint32_t now = 0;
  step(w, now, false, 1000);
  TEST_ASSERT_TRUE(isPassItOn(out.frame));
  const Received r = commandFrom(1, EVERYONE, Cmd::Show);
  frame(w, now, false, -1, &r, 1);
  now += 16;
  step(w, now, false, 1500);
  int lit = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) lit += !(out.frame.at(x, y) == (Rgb{0, 0, 0}));
  TEST_ASSERT_TRUE(lit > 0 && lit < AROUND * ALONG / 2);  // pass it on lights every pixel; now only the band is there
  step(w, now, false, 6000);  // 7.5 s in: the burst
  TEST_ASSERT_EQUAL_UINT8(255, out.star.led[0].w);
  press(w, now, 200);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  TEST_ASSERT_EQUAL_UINT8(255, out.star.led[0].w);  // the show goes on
  step(w, now, false, 2500);  // past ten seconds
  TEST_ASSERT_TRUE(isSnow(out.frame));
}

void test_a_wand_with_an_empty_cell_ignores_find_and_show() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100, 3100);  // dark
  Received r = commandFrom(1, MAC, Cmd::Find);
  frame(w, now, false, -1, &r, 1);
  now += 16;
  step(w, now, false, 100);
  TEST_ASSERT_TRUE(allBlack());
  r = commandFrom(2, EVERYONE, Cmd::Show);
  frame(w, now, false, -1, &r, 1);
  now += 7500;
  frame(w, now, false);
  TEST_ASSERT_TRUE(allBlack());
}

void test_remote_everyone_together() {
  fresh();
  Wand w({0, true, 0, true}, MAC);
  frame(w, 0, false);
  const Received r = commandFrom(5, EVERYONE, Cmd::Together);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_FALSE(w.settings().solo);
  TEST_ASSERT_TRUE(sawChange);
  TEST_ASSERT_TRUE(onlyWhiteRings());
}

static bool starBlack() {
  for (const Rgbw& l : out.star.led)
    if (l.r || l.g || l.b || l.w) return false;
  return true;
}

void test_a_three_second_hold_turns_the_lights_off_and_asks_for_sleep() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100);
  TEST_ASSERT_FALSE(out.sleep);
  step(w, now, true, 2900);  // not yet
  TEST_ASSERT_FALSE(out.sleep);
  step(w, now, true, 300);   // 3.2 s held
  TEST_ASSERT_TRUE(out.sleep);
  TEST_ASSERT_TRUE(allBlack());
  TEST_ASSERT_TRUE(starBlack());
  step(w, now, false, 500);  // it stays off after the button is let go
  TEST_ASSERT_TRUE(out.sleep);
  TEST_ASSERT_TRUE(allBlack());
}

void test_the_hold_for_off_leaves_the_mode_as_it_was() {
  // The hold passes the long press on its way, which switches the mode. That
  // must be undone, in the wand and in what is saved.
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100);
  step(w, now, true, 3200);
  TEST_ASSERT_TRUE(out.sleep);
  TEST_ASSERT_FALSE(w.settings().solo);
  Wand solo({0, true, 0, true}, MAC);
  now = 0;
  step(solo, now, false, 100);
  step(solo, now, true, 3200);
  TEST_ASSERT_TRUE(solo.settings().solo);
}

void test_a_long_press_alone_does_not_ask_for_sleep() {
  fresh();
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  press(w, now, 2000);
  TEST_ASSERT_FALSE(out.sleep);
  TEST_ASSERT_TRUE(w.settings().solo);
}

void test_the_hold_for_off_also_works_on_an_empty_cell() {
  fresh();
  Wand w({1, false, 0, true}, MAC);
  frame(w, 1000, false, 3150);  // dark: the cell is empty
  uint32_t now = 2000;
  step(w, now, true, 3200);
  TEST_ASSERT_TRUE(out.sleep);
  TEST_ASSERT_TRUE(starBlack());  // not even the red blink
  TEST_ASSERT_FALSE(w.settings().solo);
}

void test_holding_at_switch_on_does_not_turn_the_lights_off() {
  fresh();
  Wand w({2, false, 0, false}, MAC);
  uint32_t now = 0;
  step(w, now, true, 5000);
  TEST_ASSERT_FALSE(out.sleep);
  TEST_ASSERT_FALSE(allBlack());
}

// ---- soft changes ----
// The wand hands out two pictures and how far the change is; they are mixed
// after the power cap (test_output).

// Pass it on with a red wand has red in every pixel and no green anywhere;
// snow is grey flakes on black.
static bool isPassItOn(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (f.at(x, y).r == 0 || f.at(x, y).g != 0) return false;
  return true;
}
static bool isSnow(const Frame& f) {
  int lit = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      if (f.at(x, y).r != f.at(x, y).g || f.at(x, y).g != f.at(x, y).b) return false;
      if (f.at(x, y).r) lit++;
    }
  return lit >= 5 && lit <= 70;
}
static bool isBlack(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (f.at(x, y) != (Rgb{0, 0, 0})) return false;
  return true;
}

void test_a_wand_fades_in_from_black() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  frame(w, now, false);
  TEST_ASSERT_EQUAL_UINT8(0, out.fadeMix);
  TEST_ASSERT_TRUE(isBlack(out.fadeFrame));
  TEST_ASSERT_EQUAL_UINT8(0, out.fadeStar.led[3].r);
  TEST_ASSERT_TRUE(isPassItOn(out.frame));
  now += 16;
  step(w, now, false, 284);
  TEST_ASSERT_UINT8_WITHIN(12, 127, out.fadeMix);
  TEST_ASSERT_TRUE(isBlack(out.fadeFrame));
  step(w, now, false, 320);
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
}

void test_an_effect_change_is_blended_for_600_ms() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
  press(w, now, 200);  // the change comes when the button is let go, 100 ms before this returns
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  uint8_t before = out.fadeMix;
  TEST_ASSERT_TRUE(before < 80);
  for (int i = 0; i < 12; i++) {  // 200 ms on: both are drawn, and the mix only rises
    frame(w, now, false);
    now += 16;
    TEST_ASSERT_TRUE(isPassItOn(out.fadeFrame));  // the effect that was left
    TEST_ASSERT_TRUE(isSnow(out.frame));          // and the new one
    TEST_ASSERT_TRUE(out.fadeMix >= before && out.fadeMix < 255);
    before = out.fadeMix;
  }
  step(w, now, false, 400);
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
  TEST_ASSERT_TRUE(isSnow(out.frame));
}

void test_a_second_change_during_a_fade_starts_from_the_effect_just_left() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  press(w, now, 200);  // to snow
  press(w, now, 200);  // 400 ms later to comet, while pass it on is still a third of the picture
  TEST_ASSERT_EQUAL_UINT8(6, w.settings().effect);
  TEST_ASSERT_TRUE(isSnow(out.fadeFrame));  // not pass it on any more
  TEST_ASSERT_TRUE(out.fadeMix < 80);       // and the fade has started again
}

void test_a_change_heard_from_a_sister_is_blended_too() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  const Received hb = heartbeatFrom(SISTER, 1000, 5, 1);
  frame(w, now, false, -1, &hb, 1);
  now += 16;
  step(w, now, false, 200);
  TEST_ASSERT_EQUAL_UINT8(5, w.settings().effect);
  TEST_ASSERT_TRUE(isPassItOn(out.fadeFrame));
  TEST_ASSERT_TRUE(isSnow(out.frame));
  TEST_ASSERT_TRUE(out.fadeMix > 40 && out.fadeMix < 140);
}

void test_a_pulse_is_not_faded() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 1000);
  press(w, now, 200);
  frame(w, now, false, -1, nullptr, 0, {1.0f, 0.0f, 0.0f, true});
  now += 16;
  step(w, now, false, 100);
  TEST_ASSERT_TRUE(out.fadeMix < 255);
  bool inNew = false, inOld = false;
  for (uint8_t y = 0; y < ALONG; y++) {
    inNew |= out.frame.at(0, y).r > 150;
    inOld |= out.fadeFrame.at(0, y).r > 150;
  }
  TEST_ASSERT_TRUE(inNew && inOld);
}

void test_nothing_is_faded_while_asleep_or_showing_a_sign() {
  Wand w({4, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100);
  step(w, now, true, 900);  // the long press, during the fade-in
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
  step(w, now, true, OFF_PRESS_MS);
  TEST_ASSERT_TRUE(out.sleep);
  TEST_ASSERT_EQUAL_UINT8(255, out.fadeMix);
}

void test_no_pulse_from_a_wand_that_is_asleep() {
  Wand w({0, false, 0, true}, MAC);
  uint32_t now = 0;
  step(w, now, false, 100);
  step(w, now, true, OFF_PRESS_MS + 200);
  step(w, now, false, 100);
  fresh();
  frame(w, now, false, -1, nullptr, 0, {1.0f, 0.0f, 0.0f, true});
  now += 16;
  step(w, now, false, 200);
  for (int i = 0; i < sentCount; i++) TEST_ASSERT_TRUE(sent[i].type != MsgType::Pulse);
}


int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_in_the_saved_effect_and_mode);
  RUN_TEST(test_out_of_range_settings_fall_back);
  RUN_TEST(test_short_press_goes_to_the_next_effect_and_wraps);
  RUN_TEST(test_long_press_switches_mode_and_shows_the_sign_for_a_second);
  RUN_TEST(test_holding_at_switch_on_picks_a_colour);
  RUN_TEST(test_star_glows_in_the_own_colour);
  RUN_TEST(test_low_battery_dims_then_blinks_the_star_red);
  RUN_TEST(test_dark_blanks_the_panel_and_ignores_the_button);
  RUN_TEST(test_no_cell_means_no_battery_trouble);
  RUN_TEST(test_sends_a_heartbeat_twice_a_second);
  RUN_TEST(test_a_press_is_announced_at_once);
  RUN_TEST(test_follows_a_sisters_effect_change_and_saves_it);
  RUN_TEST(test_a_solo_wand_does_not_follow);
  RUN_TEST(test_an_effect_number_this_wand_does_not_have_is_ignored);
  RUN_TEST(test_a_raise_shows_a_pulse_and_sends_it_three_times);
  RUN_TEST(test_a_sisters_pulse_shows_once_in_her_colour_even_when_solo);
  RUN_TEST(test_remote_set_effect_counts_once_for_three_copies);
  RUN_TEST(test_remote_set_effect_for_all_reaches_a_solo_wand_and_leaves_it_solo);
  RUN_TEST(test_remote_set_effect_for_one_wand_makes_it_solo);
  RUN_TEST(test_remote_set_effect_with_a_number_this_wand_does_not_have_is_ignored);
  RUN_TEST(test_remote_set_solo_both_ways);
  RUN_TEST(test_remote_set_colour_is_saved_and_told);
  RUN_TEST(test_remote_set_name_is_saved_and_told);
  RUN_TEST(test_a_saved_name_that_is_not_a_letter_is_no_name);
  RUN_TEST(test_remote_state_sets_the_light);
  RUN_TEST(test_a_wand_returns_to_normal_light_a_minute_after_the_remote_went_quiet);
  RUN_TEST(test_automatic_change_takes_the_effect_from_the_clock);
  RUN_TEST(test_the_button_still_works_during_automatic_change);
  RUN_TEST(test_automatic_change_stops_when_switched_off);
  RUN_TEST(test_a_leap_of_the_clock_is_not_a_new_minute);
  RUN_TEST(test_two_wands_change_to_the_same_effect_at_the_same_moment);
  RUN_TEST(test_a_colour_or_name_from_the_remote_is_told_back_at_once);
  RUN_TEST(test_changing_the_minutes_of_automatic_change_changes_no_effect_by_itself);
  RUN_TEST(test_a_wand_switched_on_later_takes_the_effect_automatic_change_gave);
  RUN_TEST(test_two_wands_that_hear_each_other_stay_on_one_effect_through_presses_and_minutes);
  RUN_TEST(test_a_wand_that_joins_late_does_not_undo_the_effect_the_group_is_on);
  RUN_TEST(test_choosing_the_effect_that_is_already_running_changes_nothing);
  RUN_TEST(test_an_effect_from_the_remote_that_one_wand_missed_reaches_it_through_its_sister);
  RUN_TEST(test_a_star_colour_from_the_remote_is_shown_saved_and_told);
  RUN_TEST(test_a_star_colour_that_is_no_choice_is_ignored);
  RUN_TEST(test_a_saved_star_colour_is_there_at_switch_on);
  RUN_TEST(test_the_star_keeps_its_colour_while_one_effect_fades_into_the_next);
  RUN_TEST(test_a_chosen_star_colour_does_not_hide_find_or_an_empty_cell);
  RUN_TEST(test_find_blinks_the_whole_wand_white_twice_a_second_for_three_seconds);
  RUN_TEST(test_find_is_seen_even_when_the_light_is_set_to_dark);
  RUN_TEST(test_find_pressed_again_keeps_blinking_in_step);
  RUN_TEST(test_the_button_still_works_while_the_wand_is_being_found);
  RUN_TEST(test_the_show_lasts_ten_seconds_and_the_button_works_during_it);
  RUN_TEST(test_a_wand_with_an_empty_cell_ignores_find_and_show);
  RUN_TEST(test_remote_everyone_together);
  RUN_TEST(test_a_three_second_hold_turns_the_lights_off_and_asks_for_sleep);
  RUN_TEST(test_the_hold_for_off_leaves_the_mode_as_it_was);
  RUN_TEST(test_a_long_press_alone_does_not_ask_for_sleep);
  RUN_TEST(test_the_hold_for_off_also_works_on_an_empty_cell);
  RUN_TEST(test_holding_at_switch_on_does_not_turn_the_lights_off);
  RUN_TEST(test_a_wand_fades_in_from_black);
  RUN_TEST(test_an_effect_change_is_blended_for_600_ms);
  RUN_TEST(test_a_second_change_during_a_fade_starts_from_the_effect_just_left);
  RUN_TEST(test_a_change_heard_from_a_sister_is_blended_too);
  RUN_TEST(test_a_pulse_is_not_faded);
  RUN_TEST(test_nothing_is_faded_while_asleep_or_showing_a_sign);
  RUN_TEST(test_no_pulse_from_a_wand_that_is_asleep);
  return UNITY_END();
}

#include <unity.h>

#include <cstring>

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

void test_remote_next_effect_counts_once_for_three_copies() {
  Wand w({0, true, 0, true}, MAC);  // solo: the parent still gets through
  frame(w, 0, false);
  const Received r = commandFrom(9, EVERYONE, Cmd::NextEffect);
  frame(w, 16, false, -1, &r, 1);
  frame(w, 48, false, -1, &r, 1);
  frame(w, 80, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(1, w.settings().effect);
}

void test_remote_commands_for_another_wand_are_ignored() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false);
  const Received other = commandFrom(9, SISTER, Cmd::NextEffect);
  frame(w, 16, false, -1, &other, 1);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
  const Received mine = commandFrom(10, MAC, Cmd::NextEffect);
  frame(w, 32, false, -1, &mine, 1);
  TEST_ASSERT_EQUAL_UINT8(1, w.settings().effect);
}

void test_remote_light_levels() {
  Wand w({0, false, 0, true}, MAC);
  frame(w, 0, false, 3900);
  Received r = commandFrom(1, EVERYONE, Cmd::Light, LIGHT_DIM);
  frame(w, 16, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_REMOTE_DIM, out.brightness);
  r = commandFrom(2, EVERYONE, Cmd::Light, LIGHT_DARK);
  frame(w, 32, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  r = commandFrom(3, EVERYONE, Cmd::Light, 7);  // nonsense: ignored
  frame(w, 48, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(0, out.brightness);
  r = commandFrom(4, EVERYONE, Cmd::Light, LIGHT_NORMAL);
  frame(w, 64, false, -1, &r, 1);
  TEST_ASSERT_EQUAL_UINT8(BRIGHTNESS_NORMAL, out.brightness);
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
  RUN_TEST(test_remote_next_effect_counts_once_for_three_copies);
  RUN_TEST(test_remote_commands_for_another_wand_are_ignored);
  RUN_TEST(test_remote_light_levels);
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

#include <unity.h>

#include <cstdlib>
#include <initializer_list>
#include <cstring>

#include "config.h"
#include "effects/effect.h"

void setUp() {}
void tearDown() {}

static const Rgb RED = {255, 0, 0};

static EffectInput at(uint32_t timeMs, Motion m = NO_SENSOR_MOTION, uint8_t count = 1, uint8_t index = 0) {
  return {timeMs, 16, m, RED, count, index};
}
static Star star;  // what the effect last did with the star
static uint32_t starLight() {
  uint32_t s = 0;
  for (const Rgbw& l : star.led) s += l.r + l.g + l.b + l.w;
  return s;
}
static void draw(const Effect& e, const EffectInput& in, Frame& f) {
  star.fill({0, 0, 0, 0});
  e.render(in, f, star);
}
static Frame once(const Effect& e, const EffectInput& in, uint32_t seed = 1) {
  Frame f;
  e.reset(seed);
  draw(e, in, f);
  return f;
}
// Resets, then renders a frame every 16 ms for `ms`, starting at clock `fromMs`.
static Frame runFor(const Effect& e, uint32_t ms, Motion m, uint32_t fromMs = 0, bool reset = true) {
  Frame f;
  if (reset) e.reset(1);
  for (uint32_t t = 16; t <= ms; t += 16) draw(e, at(fromMs + t, m), f);
  return f;
}
static uint32_t rowLight(const Frame& f, uint8_t along) {
  uint32_t s = 0;
  for (uint8_t a = 0; a < AROUND; a++) s += f.at(a, along).r + f.at(a, along).g + f.at(a, along).b;
  return s;
}
static uint32_t rowsLight(const Frame& f, uint8_t from, uint8_t to) {
  uint32_t s = 0;
  for (uint8_t y = from; y <= to; y++) s += rowLight(f, y);
  return s;
}
static uint32_t light(const Frame& f) { return rowsLight(f, 0, ALONG - 1); }
static bool same(const Frame& a, const Frame& b, int tolerance = 0) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = a.at(x, y), q = b.at(x, y);
      if (abs(p.r - q.r) > tolerance || abs(p.g - q.g) > tolerance || abs(p.b - q.b) > tolerance) return false;
    }
  return true;
}
static uint8_t brightestRow(const Frame& f) {
  uint8_t best = 0;
  for (uint8_t y = 1; y < ALONG; y++)
    if (rowLight(f, y) > rowLight(f, best)) best = y;
  return best;
}

// ---- rainbow spiral ----

void test_rainbow_is_the_same_on_two_wands_at_the_same_time() {
  TEST_ASSERT_TRUE(same(once(RAINBOW_SPIRAL, at(5000)), once(RAINBOW_SPIRAL, at(5000))));
}

void test_rainbow_winds_around_the_tube() {
  const Frame f = once(RAINBOW_SPIRAL, at(0));
  for (uint8_t i = 0; i < AROUND; i++)
    for (uint8_t j = i + 1; j < AROUND; j++) TEST_ASSERT_TRUE(f.at(i, 0) != f.at(j, 0));
  TEST_ASSERT_TRUE(f.at(0, 4) == f.at(1, 0));  // 4 along x 8 == 1 around x 32
}

void test_rainbow_moves_and_comes_round_in_four_seconds() {
  TEST_ASSERT_FALSE(same(once(RAINBOW_SPIRAL, at(0)), once(RAINBOW_SPIRAL, at(500))));
  TEST_ASSERT_TRUE(same(once(RAINBOW_SPIRAL, at(0)), once(RAINBOW_SPIRAL, at(4000))));
}

void test_rainbow_runs_backwards_tip_down() {
  // 100 frames tip down from clock 4000 to 5600 end where a fresh run was at 2400.
  const Frame f = runFor(RAINBOW_SPIRAL, 1600, {-1.0f, 0, 0, false}, 4000);
  TEST_ASSERT_TRUE(same(f, once(RAINBOW_SPIRAL, at(2400)), 8));
}

void test_rainbow_stands_still_when_level() {
  RAINBOW_SPIRAL.reset(1);
  Frame a, b;
  draw(RAINBOW_SPIRAL, at(1000, {0, 0, 0, false}), a);
  for (uint32_t t = 1016; t <= 2000; t += 16) draw(RAINBOW_SPIRAL, at(t, {0, 0, 0, false}), b);
  TEST_ASSERT_TRUE(same(a, b, 8));
}

// ---- pass it on ----

void test_pass_it_on_alone_loops_every_two_seconds() {
  const Frame a = once(PASS_IT_ON, at(300)), b = once(PASS_IT_ON, at(2300));
  for (uint8_t y = 0; y < ALONG; y++) TEST_ASSERT_EQUAL(rowLight(a, y) > 200, rowLight(b, y) > 200);
  TEST_ASSERT_TRUE(brightestRow(once(PASS_IT_ON, at(1000))) > brightestRow(once(PASS_IT_ON, at(500))));
}

static bool hasBand(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    if (f.at(0, y).r > 100 || f.at(0, y).g > 100 || f.at(0, y).b > 100) return true;
  return false;
}
static bool allFaint(const Frame& f) {
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (f.at(x, y).r >= 40 || f.at(x, y).g >= 40 || f.at(x, y).b >= 40) return false;
  return true;
}

void test_pass_it_on_takes_turns() {
  TEST_ASSERT_TRUE(hasBand(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 0))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 1))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 2))));
  TEST_ASSERT_TRUE(allFaint(once(PASS_IT_ON, at(3000, NO_SENSOR_MOTION, 3, 0))));
  TEST_ASSERT_TRUE(hasBand(once(PASS_IT_ON, at(3000, NO_SENSOR_MOTION, 3, 1))));
}

void test_pass_it_on_rests_in_its_own_colour() {
  const Frame f = once(PASS_IT_ON, at(1000, NO_SENSOR_MOTION, 3, 2));
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) TEST_ASSERT_TRUE(f.at(x, y) == (Rgb{15, 0, 0}));
}

// ---- fire ----

void test_fire_burns_at_the_low_end_and_rises() {
  const Frame up = runFor(FIRE, 3000, {1.0f, 0, 0, false});
  TEST_ASSERT_TRUE(rowsLight(up, 0, 7) > 0);
  TEST_ASSERT_TRUE(rowsLight(up, 0, 7) > rowsLight(up, 24, 31));
  const Frame down = runFor(FIRE, 3000, {-1.0f, 0, 0, false});
  TEST_ASSERT_TRUE(rowsLight(down, 24, 31) > rowsLight(down, 0, 7));
}

void test_fire_is_warm() {
  const Frame f = runFor(FIRE, 3000, {1.0f, 0, 0, false});
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      TEST_ASSERT_TRUE(f.at(x, y).r >= f.at(x, y).g);
      TEST_ASSERT_TRUE(f.at(x, y).g >= f.at(x, y).b);
    }
}

// ---- liquid light ----

void test_liquid_pools_at_the_low_end() {
  const Frame up = runFor(LIQUID_LIGHT, 3000, {1.0f, 0, 0, false});
  for (uint8_t y = 0; y <= 10; y++) TEST_ASSERT_TRUE(rowLight(up, y) > 0);
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(up, 20, 31));
  const Frame down = runFor(LIQUID_LIGHT, 3000, {-1.0f, 0, 0, false});
  for (uint8_t y = 21; y <= 31; y++) TEST_ASSERT_TRUE(rowLight(down, y) > 0);
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(down, 0, 11));
}

void test_liquid_is_not_thrown_about_by_movement() {
  const Frame f = runFor(LIQUID_LIGHT, 3000, {1.0f, 1.0f, 0, false});
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(f, 22, 31));
}

void test_liquid_sloshes_when_tipped() {
  const Frame rest = runFor(LIQUID_LIGHT, 3000, {1.0f, 0, 0, false});
  uint32_t most = 0;
  Frame f;
  for (uint32_t t = 3016; t <= 4000; t += 16) {
    draw(LIQUID_LIGHT, at(t, {-1.0f, 0, 0, false}), f);
    if (rowsLight(f, 12, 19) > most) most = rowsLight(f, 12, 19);
  }
  TEST_ASSERT_TRUE(most > rowsLight(rest, 12, 19));
}

// ---- sparkle ----

static int litPixels(const Frame& f) {
  int n = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++)
      if (f.at(x, y) != (Rgb{0, 0, 0})) n++;
  return n;
}
// The largest change of any channel of any pixel between two frames.
static int biggestStep(const Frame& a, const Frame& b) {
  int most = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = a.at(x, y), q = b.at(x, y);
      for (int d : {abs(p.r - q.r), abs(p.g - q.g), abs(p.b - q.b)})
        if (d > most) most = d;
    }
  return most;
}
// How much two frames differ, summed over all pixels.
static uint32_t difference(const Frame& a, const Frame& b) {
  uint32_t s = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = a.at(x, y), q = b.at(x, y);
      s += abs(p.r - q.r) + abs(p.g - q.g) + abs(p.b - q.b);
    }
  return s;
}

void test_sparkle_twinkles_by_itself() {
  Frame f;
  SPARKLE.reset(1);
  for (uint32_t t = 16; t <= 4000; t += 16) {
    draw(SPARKLE, at(t, {1.0f, 0, 0, false}), f);
    if (t < 1000) continue;
    TEST_ASSERT_TRUE(litPixels(f) >= 6);
    TEST_ASSERT_TRUE(litPixels(f) <= 70);
  }
}

void test_moving_adds_at_most_half_to_sparkle() {
  uint64_t sum[2] = {0, 0};
  Frame f;
  for (int moving = 0; moving < 2; moving++) {
    SPARKLE.reset(1);
    for (uint32_t t = 16; t <= 4000; t += 16) {
      draw(SPARKLE, at(t, {1.0f, (float)moving, 0, false}), f);
      sum[moving] += light(f);
    }
  }
  TEST_ASSERT_TRUE(sum[1] > sum[0]);
  TEST_ASSERT_TRUE(sum[1] < sum[0] * 17 / 10);
}

void test_sparkle_fades_softly() {
  for (float movement : {0.0f, 1.0f}) {
    Frame f, before;
    SPARKLE.reset(1);
    draw(SPARKLE, at(16, {1.0f, movement, 0, false}), before);
    for (uint32_t t = 32; t <= 3000; t += 16) {
      draw(SPARKLE, at(t, {1.0f, movement, 0, false}), f);
      TEST_ASSERT_TRUE(biggestStep(before, f) <= 45);
      before = f;
    }
  }
}

void test_sparkle_uses_the_own_colour() {
  Frame f;
  SPARKLE.reset(1);
  for (uint32_t t = 16; t <= 2000; t += 16) {
    EffectInput in = at(t, {1.0f, 1.0f, 0, false});
    in.ownColour = {0, 0, 255};
    draw(SPARKLE, in, f);
  }
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = f.at(x, y);
      TEST_ASSERT_TRUE((p.r == 0 && p.g == 0) || (p.r == p.g && p.g == p.b));
    }
}

// ---- snow ----

void test_snow_is_white_flakes() {
  Frame f;
  SNOW.reset(1);
  for (uint32_t t = 16; t <= 3000; t += 16) {
    draw(SNOW, at(t), f);
    TEST_ASSERT_TRUE(litPixels(f) >= 5);
    TEST_ASSERT_TRUE(litPixels(f) <= 70);
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 0; x < AROUND; x++) TEST_ASSERT_TRUE(f.at(x, y).r == f.at(x, y).g && f.at(x, y).g == f.at(x, y).b);
  }
}

void test_snow_hangs_almost_still_when_level() {
  uint32_t moved[2];
  int i = 0;
  for (float up : {0.0f, 1.0f}) {
    const Frame a = runFor(SNOW, 1000, {up, 0, 0, false});
    const Frame b = runFor(SNOW, 500, {up, 0, 0, false}, 1000, false);
    moved[i++] = difference(a, b);
  }
  TEST_ASSERT_TRUE(moved[0] * 2 < moved[1]);
}

// How well `later` matches `earlier` moved `shift` LEDs toward the tip.
static uint32_t overlap(const Frame& later, const Frame& earlier, int shift) {
  uint32_t s = 0;
  for (int y = 1; y < ALONG - 1; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const uint8_t p = later.at(x, (uint8_t)y).r, q = earlier.at(x, (uint8_t)(y - shift)).r;
      s += p < q ? p : q;
    }
  return s;
}

void test_snow_drifts_to_the_low_end() {
  const Frame a = runFor(SNOW, 1000, {1.0f, 0, 0, false});
  const Frame b = runFor(SNOW, 150, {1.0f, 0, 0, false}, 1000, false);
  TEST_ASSERT_TRUE(overlap(b, a, -1) > overlap(b, a, 1));  // tip up: toward the handle
  const Frame c = runFor(SNOW, 1000, {-1.0f, 0, 0, false});
  const Frame d = runFor(SNOW, 150, {-1.0f, 0, 0, false}, 1000, false);
  TEST_ASSERT_TRUE(overlap(d, c, 1) > overlap(d, c, -1));
}

void test_snow_twinkles_the_star_white() {
  runFor(SNOW, 1000, NO_SENSOR_MOTION);
  const Star first = star;
  for (const Rgbw& l : star.led) TEST_ASSERT_TRUE(l.r == 0 && l.g == 0 && l.b == 0 && l.w > 0);
  runFor(SNOW, 400, NO_SENSOR_MOTION, 1000, false);
  bool changed = false;
  for (uint8_t i = 0; i < STAR_LEDS; i++) changed |= abs(star.led[i].w - first.led[i].w) > 10;
  TEST_ASSERT_TRUE(changed);
}

// ---- comet ----

void test_comet_is_on_the_clock_and_comes_every_three_seconds() {
  TEST_ASSERT_TRUE(same(once(COMET, at(700), 1), once(COMET, at(700), 99)));  // another wand: another seed
  TEST_ASSERT_TRUE(same(once(COMET, at(700)), once(COMET, at(3700))));
  TEST_ASSERT_FALSE(same(once(COMET, at(700)), once(COMET, at(1300))));
}

void test_comet_climbs_with_nothing_ahead_of_its_head() {
  const uint8_t a = brightestRow(once(COMET, at(300))), b = brightestRow(once(COMET, at(900))),
                c = brightestRow(once(COMET, at(1500)));
  TEST_ASSERT_TRUE(a < b && b < c);
  const Frame f = once(COMET, at(900));
  TEST_ASSERT_EQUAL_UINT32(0, rowsLight(f, b + 2, ALONG - 1));
  TEST_ASSERT_TRUE(rowsLight(f, b > 10 ? b - 10 : 0, b) > 0);
}

void test_comet_leaves_the_tube_and_flashes_the_star() {
  TEST_ASSERT_EQUAL_UINT32(0, light(once(COMET, at(2900))));
  once(COMET, at(1000));
  const uint32_t flying = starLight();
  once(COMET, at(2100));
  TEST_ASSERT_TRUE(starLight() > 4 * flying);
}

// ---- fairy lights ----

static bool isOneOfTheFive(Rgb p) {
  static const Rgb FIVE[5] = {{255, 0, 0}, {0, 255, 0}, {255, 150, 0}, {0, 60, 255}, {255, 40, 120}};
  const int top = p.r > p.g ? (p.r > p.b ? p.r : p.b) : (p.g > p.b ? p.g : p.b);
  for (const Rgb& c : FIVE)
    if (abs(p.r - c.r * top / 255) <= 6 && abs(p.g - c.g * top / 255) <= 6 && abs(p.b - c.b * top / 255) <= 6) return true;
  return false;
}

static const Motion STILL = {1.0f, 0, 0, false};
static const Motion WALKING = {1.0f, 1.0f, 0, false};
// A bulb in the middle of a twinkle: every channel lit. (None of the five
// colours has more than 40 in its weakest channel.)
static int twinkling(const Frame& f) {
  int n = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = f.at(x, y);
      if (p.r > 80 && p.g > 80 && p.b > 80) n++;
    }
  return n;
}

void test_fairy_lights_are_bulbs_at_fixed_places_in_five_colours() {
  const Frame early = runFor(FAIRY_LIGHTS, 1000, STILL);
  const Frame late = runFor(FAIRY_LIGHTS, 8000, STILL, 1000, false);
  TEST_ASSERT_TRUE(litPixels(early) >= 26 && litPixels(early) <= 30);
  int coloured = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      TEST_ASSERT_EQUAL(early.at(x, y) != (Rgb{0, 0, 0}), late.at(x, y) != (Rgb{0, 0, 0}));
      if (late.at(x, y) != (Rgb{0, 0, 0}) && isOneOfTheFive(late.at(x, y))) coloured++;
    }
  // all but the few that are twinkling at this moment
  TEST_ASSERT_TRUE(coloured >= litPixels(late) - 4);
}

void test_fairy_lights_breathe() {
  Frame f, before;
  FAIRY_LIGHTS.reset(1);
  draw(FAIRY_LIGHTS, at(16, STILL), before);
  uint32_t least = light(before), most = least;
  long steps = 0, sudden = 0;
  for (uint32_t t = 32; t <= 12000; t += 16) {
    draw(FAIRY_LIGHTS, at(t, STILL), f);
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 0; x < AROUND; x++) {
        const Rgb p = f.at(x, y), q = before.at(x, y);
        if (p == (Rgb{0, 0, 0})) continue;
        const int now = p.r > p.g ? (p.r > p.b ? p.r : p.b) : (p.g > p.b ? p.g : p.b);
        const int was = q.r > q.g ? (q.r > q.b ? q.r : q.b) : (q.g > q.b ? q.g : q.b);
        steps++;
        if (abs(now - was) >= 12) sudden++;
      }
    if (light(f) < least) least = light(f);
    if (light(f) > most) most = light(f);
    before = f;
  }
  // Soft, but for the odd twinkle; and the whole string is never at rest.
  TEST_ASSERT_TRUE(sudden * 33 < steps);
  TEST_ASSERT_TRUE(most > least + least / 4);
}

void test_fairy_lights_breathe_in_under_three_seconds() {
  // Every bulb has been both faint and bright within three seconds.
  Frame f;
  static uint8_t low[PANEL_LEDS], high[PANEL_LEDS];
  FAIRY_LIGHTS.reset(1);
  memset(low, 255, sizeof low);
  memset(high, 0, sizeof high);
  for (uint32_t t = 16; t <= 3000; t += 16) {
    draw(FAIRY_LIGHTS, at(t, STILL), f);
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 0; x < AROUND; x++) {
        const Rgb p = f.at(x, y);
        const uint8_t top = p.r > p.g ? (p.r > p.b ? p.r : p.b) : (p.g > p.b ? p.g : p.b);
        const int i = y * AROUND + x;
        if (top < low[i]) low[i] = top;
        if (top > high[i]) high[i] = top;
      }
  }
  for (int i = 0; i < PANEL_LEDS; i++)
    if (high[i]) TEST_ASSERT_TRUE(low[i] < 50 && high[i] > 235);
}

void test_fairy_lights_twinkle_when_the_wand_moves() {
  Frame f;
  long still = 0, walking = 0;
  FAIRY_LIGHTS.reset(1);
  for (uint32_t t = 16; t <= 20000; t += 16) {
    draw(FAIRY_LIGHTS, at(t, STILL), f);
    still += twinkling(f);
  }
  FAIRY_LIGHTS.reset(1);
  for (uint32_t t = 16; t <= 20000; t += 16) {
    draw(FAIRY_LIGHTS, at(t, WALKING), f);
    walking += twinkling(f);
    TEST_ASSERT_TRUE(twinkling(f) <= 12);  // glitter on the string, never the whole string white
  }
  TEST_ASSERT_TRUE(still > 0);
  TEST_ASSERT_TRUE(walking > 4 * still);
}

void test_twisting_turns_the_fairy_lights_the_way_it_turns_the_candy_cane() {
  // 62.5 degrees a second for 45 frames is a quarter turn of the picture: two LEDs.
  const Frame held = runFor(FAIRY_LIGHTS, 720, STILL);
  const Frame twisted = runFor(FAIRY_LIGHTS, 720, {1.0f, 0, 62.5f, false});
  Frame shifted;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) shifted.at(x, y) = held.at((uint8_t)((x + 2) % AROUND), y);
  TEST_ASSERT_TRUE(same(twisted, shifted, 4));
  TEST_ASSERT_FALSE(same(twisted, held, 4));

  // The candy cane's red goes the same way round.
  const Frame cane = once(CANDY_CANE, at(0, STILL));
  Frame caneTwisted;
  CANDY_CANE.reset(1);
  for (int i = 0; i < 45; i++) draw(CANDY_CANE, at(0, {1.0f, 0, 62.5f, false}), caneTwisted);
  for (uint8_t x = 0; x < AROUND; x++)
    TEST_ASSERT_INT_WITHIN(4, cane.at((uint8_t)((x + 2) % AROUND), 0).g, caneTwisted.at(x, 0).g);
}

void test_raising_the_wand_sends_a_wave_of_light_up_the_fairy_lights() {
  Frame f;
  // The same string with and without a raise at 3 s.
  static uint32_t lowPlain[80], topPlain[80], lowRaised[80], topRaised[80], starRaised[80];
  for (bool raised : {false, true}) {
    FAIRY_LIGHTS.reset(1);
    for (uint32_t t = 16; t < 3000; t += 16) draw(FAIRY_LIGHTS, at(t, STILL), f);
    for (int n = 0; n < 80; n++) {
      draw(FAIRY_LIGHTS, at(3000 + 16 * n, {1.0f, 0, 0, raised && n == 0}), f);
      (raised ? lowRaised : lowPlain)[n] = rowsLight(f, 0, 9);
      (raised ? topRaised : topPlain)[n] = rowsLight(f, 22, 31);
      if (raised) starRaised[n] = starLight();
    }
  }
  // A quarter of a second on, the handle end is lit up and the tip is not yet.
  TEST_ASSERT_TRUE(lowRaised[16] > lowPlain[16] + lowPlain[16] / 2);
  TEST_ASSERT_TRUE(topRaised[16] < topPlain[16] + topPlain[16] / 4);  // a twinkle of its own at most
  // Within about a second it has reached the tip, and the star shines brighter.
  TEST_ASSERT_TRUE(topRaised[62] > topPlain[62] + topPlain[62] / 2);
  TEST_ASSERT_TRUE(starRaised[70] > starRaised[0] + starRaised[0] / 5);
}

void test_fairy_lights_star_is_warm_white() {
  runFor(FAIRY_LIGHTS, 1000, NO_SENSOR_MOTION);
  for (const Rgbw& l : star.led) TEST_ASSERT_TRUE(l.w > 100 && l.w > l.r && l.r > l.g && l.b == 0);
}

// ---- aurora ----

void test_aurora_is_the_same_sky_on_two_wands() {
  TEST_ASSERT_TRUE(same(once(AURORA, at(123456), 1), once(AURORA, at(123456), 99)));  // another wand: another seed
  TEST_ASSERT_FALSE(same(once(AURORA, at(5000)), once(AURORA, at(65000)), 20));
}

void test_aurora_is_green_teal_and_violet_with_dark_between() {
  Frame f;
  AURORA.reset(1);
  uint32_t dark = 0, all = 0;
  for (uint32_t t = 0; t <= 20000; t += 500) {
    draw(AURORA, at(t), f);
    for (uint8_t y = 0; y < ALONG; y++)
      for (uint8_t x = 0; x < AROUND; x++) {
        const Rgb p = f.at(x, y);
        TEST_ASSERT_FALSE(p.r > p.g && p.r > p.b);
        if (p.r < 25 && p.g < 25 && p.b < 25) dark++;
        all++;
      }
  }
  TEST_ASSERT_TRUE(dark * 4 >= all);
  TEST_ASSERT_TRUE(dark * 4 <= all * 3);
}

void test_aurora_flows_slowly() {
  Frame f, before;
  AURORA.reset(1);
  draw(AURORA, at(16, {1.0f, 0, 0, false}), before);
  for (uint32_t t = 32; t <= 10000; t += 16) {
    draw(AURORA, at(t, {1.0f, 0, 0, false}), f);
    TEST_ASSERT_TRUE(biggestStep(before, f) <= 30);
    before = f;
  }
}

void test_twisting_turns_the_aurora() {
  const Frame still = runFor(AURORA, 2000, {1.0f, 0, 0, false});
  const Frame twisted = runFor(AURORA, 2000, {1.0f, 0, 40.0f, false});
  TEST_ASSERT_FALSE(same(still, twisted, 20));
  // What the sensor reads when the wand is still does not turn it.
  const Frame noise = runFor(AURORA, 2000, {1.0f, 0, 3.0f, false});
  TEST_ASSERT_TRUE(same(still, noise));
}

// ---- fireworks ----

static bool starBursting() {
  for (const Rgbw& l : star.led)
    if (l.r > 200 || l.g > 200 || l.b > 200 || l.w > 200) return true;
  return false;
}
// Runs fireworks from its start until the star bursts; returns the clock then.
static uint32_t untilBurst(Frame& f, uint32_t fromMs, uint32_t limitMs, Motion m = {1.0f, 0, 0, false}) {
  for (uint32_t t = fromMs + 16; t <= limitMs; t += 16) {
    draw(FIREWORKS, at(t, m), f);
    if (starBursting()) return t;
  }
  return 0;
}

void test_fireworks_go_up_by_themselves_and_burst_in_the_star() {
  Frame f;
  FIREWORKS.reset(1);
  draw(FIREWORKS, at(16), f);
  TEST_ASSERT_EQUAL_UINT32(0, starLight());
  const uint32_t first = untilBurst(f, 16, 6000);
  TEST_ASSERT_TRUE(first > 0);
  // After it the star goes dark again, and another comes within 4.5 s.
  uint32_t darkAt = 0;
  for (uint32_t t = first + 16; t <= first + 2000 && !darkAt; t += 16) {
    draw(FIREWORKS, at(t), f);
    if (starLight() == 0) darkAt = t;
  }
  TEST_ASSERT_TRUE(darkAt > 0);
  const uint32_t second = untilBurst(f, darkAt, first + 4600);
  TEST_ASSERT_TRUE(second >= first + 2500);
}

void test_the_rocket_climbs_before_the_burst() {
  Frame f;
  FIREWORKS.reset(1);
  const uint32_t burst = untilBurst(f, 0, 6000);
  FIREWORKS.reset(1);
  uint8_t rows[3] = {0, 0, 0};
  for (uint32_t t = 16; t < burst; t += 16) {
    draw(FIREWORKS, at(t), f);
    if (t + 800 >= burst && !rows[0]) rows[0] = brightestRow(f);
    if (t + 500 >= burst && !rows[1]) rows[1] = brightestRow(f);
    if (t + 200 >= burst && !rows[2]) rows[2] = brightestRow(f);
  }
  TEST_ASSERT_TRUE(rows[0] < rows[1] && rows[1] < rows[2]);
}

void test_raising_the_wand_sends_a_rocket_at_once() {
  Frame f;
  FIREWORKS.reset(1);
  const uint32_t first = untilBurst(f, 0, 6000);
  uint32_t t = first;
  for (; t < first + 1200; t += 16) draw(FIREWORKS, at(t), f);  // let the burst die away
  draw(FIREWORKS, at(t, {1.0f, 0, 0, true}), f);
  const uint32_t next = untilBurst(f, t, t + 1300);
  TEST_ASSERT_TRUE(next > 0);
}

void test_pumping_the_wand_does_not_bring_more_fireworks_than_one_a_second() {
  Frame f;
  FIREWORKS.reset(1);
  uint32_t last = 0;
  bool was = false;
  for (uint32_t t = 16; t <= 10000; t += 16) {
    draw(FIREWORKS, at(t, {1.0f, 1.0f, 0, true}), f);
    const bool white = star.led[0].w == 255;  // the first instant of a burst
    if (white && !was) {
      if (last) TEST_ASSERT_TRUE(t - last >= 1000);
      last = t;
    }
    was = white;
  }
  TEST_ASSERT_TRUE(last > 0);
}

// ---- candy cane ----

void test_candy_cane_is_red_and_white_stripes() {
  const Frame f = once(CANDY_CANE, at(0));
  int red = 0, white = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND; x++) {
      const Rgb p = f.at(x, y);
      TEST_ASSERT_TRUE(p.g == p.b && p.r >= p.g && p.g <= 160);
      if (p.g < 40) red++;
      if (p.g > 110) white++;
    }
  TEST_ASSERT_TRUE(red * 10 >= PANEL_LEDS * 3);
  TEST_ASSERT_TRUE(white * 10 >= PANEL_LEDS * 3);
  // The stripes wind: one LED along is half an LED round.
  TEST_ASSERT_TRUE(f.at(0, 0) == f.at(7, 2));
}

void test_candy_cane_turns_once_in_six_seconds() {
  TEST_ASSERT_TRUE(same(once(CANDY_CANE, at(0), 1), once(CANDY_CANE, at(6000), 99)));
  TEST_ASSERT_FALSE(same(once(CANDY_CANE, at(0)), once(CANDY_CANE, at(1500)), 20));
}

void test_twisting_turns_the_candy_cane() {
  Frame a, b;
  CANDY_CANE.reset(1);
  for (int i = 0; i < 60; i++) draw(CANDY_CANE, at(0, {1.0f, 0, 0, false}), a);
  CANDY_CANE.reset(1);
  for (int i = 0; i < 60; i++) draw(CANDY_CANE, at(0, {1.0f, 0, 60.0f, false}), b);
  TEST_ASSERT_FALSE(same(a, b, 20));
}

// ---- all of them ----

void test_the_table_is_in_the_spec_order() {
  TEST_ASSERT_EQUAL_UINT8(11, EFFECT_COUNT);
  const char* names[11] = {"rainbow spiral", "fire",         "liquid light", "sparkle",   "pass it on", "snow",
                           "comet",          "fairy lights", "aurora",       "fireworks", "candy cane"};
  const char* shorts[11] = {"rain", "fire", "liquid", "spark", "pass", "snow", "comet", "fairy", "aurora", "firewk", "cane"};
  for (int i = 0; i < 11; i++) {
    TEST_ASSERT_EQUAL_STRING(names[i], EFFECTS[i]->name);
    TEST_ASSERT_EQUAL_STRING(shorts[i], EFFECTS[i]->shortName);
    TEST_ASSERT_EQUAL_STRING(shorts[i], effectShortName(i));
  }
  TEST_ASSERT_EQUAL_STRING("?", effectShortName(11));
}

void test_a_long_gap_between_frames_is_survived() {
  for (uint8_t i = 0; i < EFFECT_COUNT; i++) {
    const Effect& e = *EFFECTS[i];
    Frame f = runFor(e, 1000, NO_SENSOR_MOTION);
    EffectInput late = at(6000);
    late.dtMs = 5000;
    draw(e, late, f);
    f = runFor(e, 1000, NO_SENSOR_MOTION, 6000, false);
    TEST_ASSERT_TRUE(light(f) < 255u * 3 * PANEL_LEDS);
  }
}

// Panel and star are checked apart: neither may flash fast.
static void assertNoFastFlashing(const uint32_t* lights, int count, const char* name) {
  uint32_t peak = 0;
  for (int n = 0; n < count; n++)
    if (lights[n] > peak) peak = lights[n];
  // A flash: the light rising from under 30 % of the peak to over 70 %.
  static uint16_t flashAt[1250];
  int flashes = 0;
  bool low = true;
  for (int n = 0; n < count; n++) {
    if (lights[n] < 0.3 * peak) low = true;
    if (low && lights[n] > 0.7 * peak) {
      low = false;
      flashAt[flashes++] = (uint16_t)n;
    }
  }
  // four flashes inside one second (62 frames) would be too fast
  for (int k = 3; k < flashes; k++) TEST_ASSERT_TRUE_MESSAGE(flashAt[k] - flashAt[k - 3] > 62, name);
}

// One side of the tube: what somebody standing next to the wand sees.
static uint32_t sideLight(const Frame& f) {
  uint32_t s = 0;
  for (uint8_t y = 0; y < ALONG; y++)
    for (uint8_t x = 0; x < AROUND / 2; x++) s += f.at(x, y).r + f.at(x, y).g + f.at(x, y).b;
  return s;
}

void test_no_effect_flashes_faster_than_three_times_a_second() {
  static uint32_t panel[1250], side[1250], starLights[1250];
  for (uint8_t i = 0; i < EFFECT_COUNT; i++)
    for (float movement : {0.0f, 0.4f, 1.0f})
      for (float twist : {0.0f, TWIST_MAX_DPS})  // the most the motion tracker gives
        for (bool raising : {false, true}) {
          const Effect& e = *EFFECTS[i];
          e.reset(7);
          Frame f;
          for (int n = 0; n < 1250; n++) {  // 20 s
            // Raising: as often as the motion tracker allows.
            const bool raise = raising && n % (int)(RAISE_GAP_MS / 16) == 0;
            draw(e, at(16 * (n + 1), {1.0f, movement, twist, raise}), f);
            panel[n] = light(f);
            side[n] = sideLight(f);
            starLights[n] = starLight();
          }
          assertNoFastFlashing(panel, 1250, e.name);
          assertNoFastFlashing(side, 1250, e.name);
          assertNoFastFlashing(starLights, 1250, e.name);
        }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_rainbow_is_the_same_on_two_wands_at_the_same_time);
  RUN_TEST(test_rainbow_winds_around_the_tube);
  RUN_TEST(test_rainbow_moves_and_comes_round_in_four_seconds);
  RUN_TEST(test_rainbow_runs_backwards_tip_down);
  RUN_TEST(test_rainbow_stands_still_when_level);
  RUN_TEST(test_pass_it_on_alone_loops_every_two_seconds);
  RUN_TEST(test_pass_it_on_takes_turns);
  RUN_TEST(test_pass_it_on_rests_in_its_own_colour);
  RUN_TEST(test_fire_burns_at_the_low_end_and_rises);
  RUN_TEST(test_fire_is_warm);
  RUN_TEST(test_liquid_pools_at_the_low_end);
  RUN_TEST(test_liquid_is_not_thrown_about_by_movement);
  RUN_TEST(test_liquid_sloshes_when_tipped);
  RUN_TEST(test_sparkle_twinkles_by_itself);
  RUN_TEST(test_moving_adds_at_most_half_to_sparkle);
  RUN_TEST(test_sparkle_fades_softly);
  RUN_TEST(test_sparkle_uses_the_own_colour);
  RUN_TEST(test_snow_is_white_flakes);
  RUN_TEST(test_snow_hangs_almost_still_when_level);
  RUN_TEST(test_snow_drifts_to_the_low_end);
  RUN_TEST(test_snow_twinkles_the_star_white);
  RUN_TEST(test_comet_is_on_the_clock_and_comes_every_three_seconds);
  RUN_TEST(test_comet_climbs_with_nothing_ahead_of_its_head);
  RUN_TEST(test_comet_leaves_the_tube_and_flashes_the_star);
  RUN_TEST(test_fairy_lights_are_bulbs_at_fixed_places_in_five_colours);
  RUN_TEST(test_fairy_lights_breathe);
  RUN_TEST(test_fairy_lights_breathe_in_under_three_seconds);
  RUN_TEST(test_fairy_lights_twinkle_when_the_wand_moves);
  RUN_TEST(test_twisting_turns_the_fairy_lights_the_way_it_turns_the_candy_cane);
  RUN_TEST(test_raising_the_wand_sends_a_wave_of_light_up_the_fairy_lights);
  RUN_TEST(test_fairy_lights_star_is_warm_white);
  RUN_TEST(test_aurora_is_the_same_sky_on_two_wands);
  RUN_TEST(test_aurora_is_green_teal_and_violet_with_dark_between);
  RUN_TEST(test_aurora_flows_slowly);
  RUN_TEST(test_twisting_turns_the_aurora);
  RUN_TEST(test_fireworks_go_up_by_themselves_and_burst_in_the_star);
  RUN_TEST(test_the_rocket_climbs_before_the_burst);
  RUN_TEST(test_raising_the_wand_sends_a_rocket_at_once);
  RUN_TEST(test_pumping_the_wand_does_not_bring_more_fireworks_than_one_a_second);
  RUN_TEST(test_candy_cane_is_red_and_white_stripes);
  RUN_TEST(test_candy_cane_turns_once_in_six_seconds);
  RUN_TEST(test_twisting_turns_the_candy_cane);
  RUN_TEST(test_the_table_is_in_the_spec_order);
  RUN_TEST(test_a_long_gap_between_frames_is_survived);
  RUN_TEST(test_no_effect_flashes_faster_than_three_times_a_second);
  return UNITY_END();
}

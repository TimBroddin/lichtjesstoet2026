# Gentle Effects, Round 1 (Wands Only) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Eleven effects that look their best with calm movement, soft changes between them, a "raise" gesture in place of the flick, and a battery percentage that follows a real cell, with the radio messages unchanged.

**Architecture:** Everything is in `firmware/lib/core` and tested on the Mac. `Motion` changes shape (movement, twist, raise), `Effect::render` also gets the star, six effect files are added, and `Wand` blends the old and the new effect for 0.6 s. The board program only gains a serial test key and a new report line.

**Tech Stack:** PlatformIO (`~/.platformio/penv/bin/pio`), Unity host tests in the `native` environment, Arduino core for ESP32.

**Spec:** `docs/superpowers/specs/2026-12-08-gentle-effects-and-remote-menu-design.md`, section "Round 1". Round 2 (radio version 2, the remote's menu) gets its own plan.

## Global Constraints

- All commands run from `firmware/`. Host tests: `~/.platformio/penv/bin/pio test -e native`. Builds: `pio run -e wand -e bringup -e remote`.
- Uploading: always `--upload-port`, only to a port whose board is known. Never a port with VID:PID 303A:1001.
- Radio messages stay at version 1: no change to `protocol.h` or `protocol.cpp`.
- The effect order is fixed: rainbow spiral, fire, liquid light, sparkle, pass it on, snow, comet, fairy lights, aurora, fireworks, candy cane. Short names: rain, fire, liquid, spark, pass, snow, comet, fairy, aurora, firewk, cane.
- No effect or gesture is better when the wand is moved fast: `movement` never exceeds 1 and is already 1 at 0.25 g or 120 degrees per second.
- No light flashes faster than three times a second (the existing test runs over all eleven effects, at movement 0, 0.4 and 1).
- Files in `lib/core` include only the C++ standard library and each other.
- Wand 2's exception for swapped sensor wires (`src/hw/imu.cpp`) is not touched.
- The working firmware is tagged `parade-fallback` (commit `6d9c2f5`). The result of this plan is tagged `parade-round1`.
- Every task ends with a commit. Commit signing is not bypassed; if signing fails, the work goes on and the commit is retried later.

## Review Focus

1. **A sensor that is not perfectly calibrated** (gyro reads 15 °/s at rest, gravity reads 1.05 g): a still wand must show no movement and no twist, or aurora and candy cane turn by themselves (Task 1).
2. **A wand held up for a long time, or shaken up and down:** one raise per lowering, at most one a second (Task 1).
3. **A long gap between frames** must not make a new effect hang, jump or overflow (Task 4, the existing test over all effects).
4. **An effect change during a fade** (two quick presses) must not show a stale or uninitialised picture (Task 5).
5. **A cell voltage between two table points, above the top or below the bottom** must give a percentage that never goes up when the voltage goes down (Task 6).

---

## File Structure

```
lib/core/
  config.h                 flick constants go; movement and raise constants come
  motion.h / motion.cpp    Motion {up, movement, twist, raise}
  colour.h / colour.cpp    + mix() for Rgb and Rgbw
  battery.cpp              batteryPercent() from a table
  wand.h / wand.cpp        raise sends the pulse; crossfade; star handed to effects
  effects/effect.h         Motion, render(in, frame, star)
  effects/sparkle.cpp      rewritten: twinkles by itself, soft
  effects/liquid_light.cpp no random pushes; ripple from movement
  effects/snow.cpp  comet.cpp  fairy_lights.cpp  aurora.cpp  fireworks.cpp  candy_cane.cpp   new
  effects/table.cpp  names.cpp   eleven entries
src/wand/main.cpp          report line; serial 'r' fakes a raise
test/test_motion, test_effects, test_wand, test_battery, test_colour   changed and extended
```

---

### Task 1: Motion (movement, twist, raise)

**Files:** `lib/core/effects/effect.h`, `lib/core/motion.h`, `lib/core/motion.cpp`, `lib/core/config.h`, `test/test_motion/test_main.cpp`; every use of `shake` and `flick` in `lib/core`, `src/wand/main.cpp` and the tests is renamed so the tree builds.

**Interfaces (produces):**

```cpp
struct Motion {
  float up;        // +1 tip up, -1 handle up, 0 level
  float movement;  // 0 still .. 1 calm movement; never more than 1
  float twist;     // degrees per second about the wand's long axis, signed
  bool raise;      // true for the one frame in which the wand was raised to the sky
};
constexpr Motion NO_SENSOR_MOTION = {1.0f, 0.4f, 0.0f, false};
// config.h
constexpr float MOVEMENT_FULL_G = 0.25f;
constexpr float MOVEMENT_FULL_DPS = 120.0f;
constexpr float RAISE_UP = 0.8f;
constexpr float RAISE_FROM = -0.3f;
constexpr uint32_t RAISE_GAP_MS = 1000;
```

`MotionTracker::update(const ImuSample&, uint32_t dtMs)` keeps its signature. The sensor's zero error is taken out: each gyro axis and the size of gravity are measured against their own slow average (time constant 4 s, started at the first reading).

- [ ] **Step 1: tests** in `test_motion` (replace the shake and flick tests):
  - `test_up_follows_gravity_along_the_wand` (kept).
  - `test_a_still_wand_has_no_movement_and_no_twist`: 3 s of `{1.05,0,0, 15,-12,9}` → `movement < 0.05`, `|twist| < 2`.
  - `test_calm_movement_is_already_full`: after 500 ms still, 300 ms at 120 °/s about Y → `movement > 0.9`; 300 ms with gravity at 1.3 g → `> 0.9`.
  - `test_movement_never_exceeds_one`: 1 s of `{3,2,2, 900,900,900}` → every sample `<= 1.0`.
  - `test_movement_dies_away`: after full movement, 300 ms still → `> 0.2`; 3 s still → `< 0.1`.
  - `test_twist_is_the_turn_about_the_long_axis`: 500 ms at `gx = 90` → twist between 70 and 95; 500 ms at `gy = 90` → `|twist| < 5`.
  - `test_raising_from_below_level_counts_once`: tip down 500 ms, tip up 1 s → exactly one raise; a further 3 s tip up → still one.
  - `test_raising_from_level_is_not_a_raise`: level 500 ms, tip up 1 s → none.
  - `test_two_raises_are_a_second_apart`: down 300 ms / up 300 ms repeated four times → 2 raises at most in 2.4 s, and never two inside 1000 ms.
  - `test_speed_does_not_matter_for_a_raise`: `up` moved from −1 to +1 over 3 s in small steps → one raise.
- [ ] **Step 2:** run `pio test -e native -f test_motion`: fails to compile (`movement` unknown).
- [ ] **Step 3:** implement; rename the other users (`shake` → `movement`, `flick` → `raise`; brace lists get the extra `0` for twist).
- [ ] **Step 4:** `pio test -e native`: all pass.
- [ ] **Step 5:** commit "Motion: calm movement, twist and raise instead of shake and flick".

### Task 2: Effects can light the star

**Files:** `lib/core/effects/effect.h`, the five effect files, `lib/core/wand.cpp`, `test/test_effects/test_main.cpp`, `test/test_wand/test_main.cpp`.

**Interfaces (produces):** `void (*render)(const EffectInput& in, Frame& out, Star& star);` The wand fills `star` with the own colour at half before calling; pulses and the battery warning are drawn after it.

- [ ] **Step 1: test** `test_an_effect_that_ignores_the_star_leaves_the_glow` in `test_wand` (rainbow: `star.led[3]` is the own colour at 128 once the fade-in is over), and the helpers in `test_effects` pass a `Star`.
- [ ] **Step 2:** fails to compile. **Step 3:** change the signature; the five effects ignore the star. **Step 4:** all pass. **Step 5:** commit "Effects are handed the star".

### Task 3: Sparkle and liquid light without shaking

**Files:** `lib/core/effects/sparkle.cpp`, `lib/core/effects/liquid_light.cpp`, `test/test_effects/test_main.cpp`.

- [ ] **Step 1: tests** (replace `test_sparkle_is_calm_when_still_and_full_when_shaken`):
  - `test_sparkle_twinkles_by_itself`: movement 0, frames from 1 s to 4 s: between 6 and 70 lit pixels in every frame.
  - `test_moving_adds_at_most_half_to_sparkle`: summed light over 4 s at movement 1 is more than at 0 and less than 1.7 times it.
  - `test_sparkle_fades_softly`: at movement 0 and 1, no channel of any pixel changes by more than 45 between two frames.
  - `test_sparkle_uses_the_own_colour` (kept).
  - `test_liquid_is_not_thrown_about_by_movement`: 3 s tip up at movement 1 → rows 22 to 31 stay black.
- [ ] **Step 2:** fail. **Step 3:** sparkle keeps a list of sparks (place, age, life 0.6 to 1.2 s, colour) with a sine-shaped rise and fall, 25 new ones a second times (1 + 0.5 × movement); liquid drops the random push and lets movement widen the breathing of its surface by at most 1 LED. **Step 4:** pass. **Step 5:** commit "Sparkle twinkles by itself; liquid light follows tilt only".

### Task 4: Six new effects

**Files:** create `lib/core/effects/snow.cpp`, `comet.cpp`, `fairy_lights.cpp`, `aurora.cpp`, `fireworks.cpp`, `candy_cane.cpp`; modify `effect.h` (externs `SNOW, COMET, FAIRY_LIGHTS, AURORA, FIREWORKS, CANDY_CANE`), `table.cpp`, `names.cpp`, `test/test_effects/test_main.cpp`, and the wand tests that assume five effects.

Looks and starting numbers are in the spec's table. One test group per effect, written before its file:

- **Snow:** every lit pixel is grey (`r == g == b`); 5 to 70 lit pixels; held level two frames 500 ms apart differ far less than tip up; tip up the picture 150 ms later matches itself shifted one LED toward the handle better than toward the tip, and the reverse tip down; the star uses only its white LED and changes over a second.
- **Comet:** the same clock gives the same frame; the brightest row climbs between 300, 900 and 1500 ms into a cycle; nothing is lit above the head; the panel is black at 2900 ms; the star is brighter at 2100 ms than at 1000 ms; a cycle is 3000 ms.
- **Fairy lights:** 12 to 20 lit pixels, the same places at 1 s and at 9 s; every bulb is one of the five colours; a bulb's brightness changes by less than 12 between frames; the star's white LED is its brightest channel.
- **Aurora:** the same clock gives the same frame; no pixel has red above both green and blue; over 20 s at least a quarter of the pixels are below 25 on every channel on average; no channel changes by more than 30 between frames; frames 60 s apart differ; 2 s of twisting gives a different picture than none.
- **Fireworks:** within 6 s the star bursts (some LED above 200) and is black before; the brightest row climbs during the second before a burst; after a burst, a raise brings the next burst within 1.3 s; bursts are at least 1 s apart even with a raise in every frame.
- **Candy cane:** only red and white (`g == b`, `r >= g`), each at least 30 % of the pixels; white is at most 160; the frame at 0 equals the frame at 6000 and differs at 1500; twisting turns it.
- **All:** `test_the_table_is_in_the_spec_order` lists eleven names and short names; the long-gap test and the flash-rate test run over all eleven, the flash-rate test at movement 0, 0.4 and 1 and with a raise once a second.

- [ ] **Steps:** for each effect: tests, see them fail, implement, see them pass. Then the table, the names and the wand tests (`EFFECT_COUNT` is 11; a short press from effect 10 wraps to 0). Render each effect to a picture on the computer (a throw-away tool in the scratchpad, not in the project) and look at it before calling it done.
- [ ] **Commit** "Six new effects: snow, comet, fairy lights, aurora, fireworks, candy cane".

### Task 5: Soft changes and the raise in the wand

**Files:** `lib/core/colour.h`, `colour.cpp`, `lib/core/wand.h`, `wand.cpp`, `lib/core/config.h`, `test/test_colour/test_main.cpp`, `test/test_wand/test_main.cpp`.

**Interfaces (produces):** `Rgb mix(Rgb a, Rgb b, uint8_t k);` and `Rgbw mix(Rgbw a, Rgbw b, uint8_t k);` (k = 0 gives a, 255 gives b); `constexpr uint32_t FADE_MS = 600;`

- [ ] **Step 1: tests** in `test_wand`:
  - `test_a_wand_fades_in_from_black`: first frame black; at 300 ms each rainbow pixel is between a quarter and three quarters of its value at 700 ms (same clock); after 600 ms equal.
  - `test_an_effect_change_is_blended_for_600_ms`: from pass it on (faint red) a short press goes to snow: 300 ms after the change the frame still has red light and already has grey; after 650 ms no red.
  - `test_a_second_change_during_a_fade_starts_from_the_effect_just_left`: two presses 200 ms apart: straight after the second, the frame is the first press's effect alone.
  - `test_a_raise_shows_a_pulse_and_sends_it_three_times` (the flick test, renamed, with `{1, 0, 0, true}`).
  - `test_no_pulse_while_picking_a_colour_or_asleep` (kept behaviour, with raise).
  - in `test_colour`: `mix` at 0, 255 and 128.
- [ ] **Step 2:** fail. **Step 3:** `Wand` remembers the effect it left and when; while the fade runs it renders both and mixes panel and star. The sign, colour picking, the empty-cell state and sleep are not faded. **Step 4:** pass. **Step 5:** commit "Soft changes between effects; raising the wand sends the pulse".

### Task 6: Battery percentage from a table

**Files:** `lib/core/battery.cpp`, `battery.h` (comment), `test/test_battery/test_main.cpp`.

- [ ] **Step 1: tests:** 4100 → 100, 3950 → 80, 3800 → 60, 3700 → 40, 3600 → 20, 3450 → 8, 3200 → 0; 4200 → 100; 3000 → 0; 3875 → 70; from 3000 to 4300 in steps of 1 the percentage never goes down.
- [ ] **Steps 2 to 5:** fail, implement (straight lines between the points), pass, commit "Battery percentage follows the cell's curve".

### Task 7: Board program, builds, documents

**Files:** `src/wand/main.cpp`, `docs/superpowers/specs/2026-12-01-led-wands-design.md`.

- [ ] The report line prints `up`, `move`, `twist`; serial `r` gives one frame with `raise` true (for a wand without a sensor on the bench).
- [ ] `pio test -e native` passes; `pio run -e wand -e bringup -e remote` builds.
- [ ] The older design document's effect list, motion paragraph, test keys and "to verify" list are brought up to date.
- [ ] Commit "Wand program: raise test key, movement in the report".

### Task 8: On the wands (needs Tim)

- [ ] Flash one connected wand whose port is known. Over serial: start-up line, every effect named in turn with `s`, frame rate at 55 or more in each, `r` shows a pulse.
- [ ] Tim looks at all eleven effects and says what to tune. Tune, reflash.
- [ ] Flash the other two wands. Check together: raising one wand sends the pulse to the others; the old remote still steps the effect and dims.
- [ ] Battery check from the spec: a wand on its cell shows 90 % or more when freshly charged and does not jump by more than a few points.
- [ ] Tag `parade-round1`.

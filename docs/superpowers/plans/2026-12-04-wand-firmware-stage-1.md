# Wand Firmware, Stage 1 (One Wand Alone) Implementation Plan

> **Carried out on 4 December 2026, with changes.** The code in `firmware/` is
> what counts where it differs from this plan:
> - No FastLED. `src/hw/led_output.cpp` sends the bytes with the Arduino
>   core's RMT calls.
> - The light level is applied after the power cap, not before.
> - Names: `sizes.h` holds the sizes, the core header for the byte stream is
>   `wire_bytes.h` (a file called `wire.h` hides Arduino's `Wire.h` on a Mac),
>   `NO_SENSOR_MOTION` replaces `STAGE1_MOTION`, `EFFECTS` is an array of
>   pointers, and the programs are in `src/wand/`, `src/bringup/` and
>   `src/remote/`.
> - Motion, wand-to-wand and the remote (steps 2 to 4) were built in the same
>   go, at Tim's request, without plans of their own.
> - The checks that need a wired wand (Task 10's bring-up) are still open.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** One wand that lights its 8×32 panel and star, switches between five effects with its button, remembers its effect, mode and colour, and protects its cell, with no motion sensor and no radio yet.

**Architecture:** A PlatformIO project in `firmware/`. Everything that decides something lives in `firmware/lib/core/` as plain C++ with no Arduino includes, and is unit-tested on the Mac in a `native` environment. `firmware/src/` holds a thin hardware layer and a main loop that only moves data between the hardware and one `Wand` object. LEDs are sent as one raw byte stream (256 three-byte panel pixels, then 7 four-byte star pixels), built and power-capped in tested code.

**Tech Stack:** PlatformIO, Arduino core 3.2.0 for ESP32 (pioarduino platform 54.03.20), FastLED (used only to clock out raw bytes), Unity for host tests.

**Spec:** `docs/superpowers/specs/2026-12-01-led-wands-design.md`. This plan covers step 1 of "If time runs short". Motion (step 2), wand-to-wand (step 3) and the remote (step 4) each get their own plan once this one runs on a wand.

## Global Constraints

- PlatformIO binary: `~/.platformio/penv/bin/pio` (the one on the PATH is broken). All commands below run from `firmware/`.
- Uploading: always `--upload-port`. The T-Energy is the CH9102 port, `/dev/cu.usbserial-<digits>` (VID:PID 1A86:55D4). Never flash a port with VID:PID 303A:1001; those are other projects' boards.
- ESP32 platform: `https://github.com/pioarduino/platform-espressif32/releases/download/54.03.20/platform-espressif32.zip`, board `esp32dev`.
- Pins: LED data GPIO 27, button GPIO 33 to GND with internal pull-up, battery GPIO 35 through a 100 k / 100 k divider, I2C GPIO 21 / 22 (unused in this stage). Never use GPIO 16, 17 or 26.
- Panel: 8 LEDs around, 32 along, 256 LEDs, data input at the handle end. Star: 7 RGBW LEDs after the panel on the same data line.
- LED current: at most 700 mA for panel and star together, idle current included.
- No whole-wand flashing faster than 3 times per second.
- Target 60 frames per second.
- Files in `firmware/lib/core/` include only the C++ standard library and each other. No `Arduino.h`, no FastLED.
- One firmware for all wands: no per-wand build flags or constants.
- The project is not a git repository yet. Task 1 creates one at the project root; every task ends with a commit.

## Review Focus

Conditions the spec implies but does not spell out, each pinned by a test in the task named:

1. **A bouncing or noisy button contact** must not produce presses, and one long hold must give exactly one long press and no short press on release (Task 5).
2. **A battery reading that hovers around a threshold** must not make the wand flip between levels, and a cell that recovers after the wand went dark must not relight it (Task 6).
3. **Saved settings that are out of range** (blank flash, or an effect number left over from a longer effect list) must start the wand in a valid state (Task 9).
4. **A long gap between frames** (the battery measurement, a stalled loop) must not make an effect misbehave or hang (Task 8).
5. **A frame brighter than the supply allows** (full white, star included) must come out under the cap, also after the brightness scale (Task 3).

---

## File Structure

```
firmware/
  platformio.ini            environments: wand, bringup, native
  lib/core/
    config.h                sizes, pins, thresholds, tunable constants
    colour.h / colour.cpp   Rgb, Rgbw, hsv(), palette, default colour
    frame.h                 Frame (8×32) and Star (7 RGBW)
    panel_map.h / .cpp      (around, along) → LED index
    wire.h / .cpp           Frame + Star → 796 raw bytes
    power.h / .cpp          current estimate and cap
    button.h / .cpp         gestures
    battery.h / .cpp        voltage → level
    effects/effect.h        Motion, EffectInput, Effect, the effect table
    effects/*.cpp           one file per effect, plus table.cpp
    signs.h / signs.cpp     the one-second mode signs
    wand.h / wand.cpp       everything a wand decides, per frame
  src/
    hw/led_output.h / .cpp  sends 796 bytes on GPIO 27
    hw/battery_adc.h / .cpp reads the cell voltage
    hw/settings.h / .cpp    saved settings (NVS)
    main.cpp                the wand
    bringup.cpp             test patterns for a freshly wired wand
  test/test_<unit>/test_main.cpp   one folder per unit
```

Every test file has this shape; later tasks show only the test functions:

```cpp
#include <unity.h>
#include "panel_map.h"
void setUp() {}
void tearDown() {}
// test functions
int main() { UNITY_BEGIN(); RUN_TEST(test_name); /* one per test */ return UNITY_END(); }
```

---

### Task 1: Project, configuration and panel mapping

**Files:**
- Create: `.gitignore` (project root), `firmware/platformio.ini`, `firmware/lib/core/config.h`, `firmware/lib/core/panel_map.h`, `firmware/lib/core/panel_map.cpp`
- Test: `firmware/test/test_panel_map/test_main.cpp`

**Interfaces:**
- Produces, in `config.h` (all `constexpr`, namespace-free):
  `uint8_t AROUND = 8`, `uint8_t ALONG = 32`, `uint16_t PANEL_LEDS = 256`, `uint8_t STAR_LEDS = 7`, `size_t WIRE_BYTES = 796`, `int PIN_LED_DATA = 27`, `int PIN_BUTTON = 33`, `int PIN_BATTERY = 35`. Later tasks add their own constants to this file.
- Produces, in `panel_map.h`:
  `struct PanelLayout { bool zigzag; bool reverseAround; bool reverseAlong; };`
  `uint16_t ledIndex(uint8_t around, uint8_t along, const PanelLayout& layout);`
  `constexpr PanelLayout PANEL_LAYOUT = {true, false, false};` in `config.h`.

- [ ] **Step 1: Create the repository and the project files**

`git init` at the project root. `.gitignore`: `.pio/`, `.DS_Store`, `cad/.*.json`, `cad/print/.*.json`.

`firmware/platformio.ini`:

```ini
[platformio]
default_envs = wand

[env:wand]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/54.03.20/platform-espressif32.zip
board = esp32dev
framework = arduino
monitor_speed = 115200
build_src_filter = +<*> -<bringup.cpp>
lib_deps = fastled/FastLED@^3.10.0
test_ignore = *

[env:bringup]
extends = env:wand
build_src_filter = +<*> -<main.cpp>

[env:native]
platform = native
test_framework = unity
build_flags = -std=gnu++17 -Wall -Wextra
```

- [ ] **Step 2: Write the failing test**

```cpp
static const PanelLayout Z = {true, false, false};
void test_zigzag_runs_up_even_columns_and_down_odd_ones() {
  TEST_ASSERT_EQUAL_UINT16(0, ledIndex(0, 0, Z));
  TEST_ASSERT_EQUAL_UINT16(7, ledIndex(7, 0, Z));
  TEST_ASSERT_EQUAL_UINT16(15, ledIndex(0, 1, Z));
  TEST_ASSERT_EQUAL_UINT16(8, ledIndex(7, 1, Z));
  TEST_ASSERT_EQUAL_UINT16(255, ledIndex(0, 31, Z));
  TEST_ASSERT_EQUAL_UINT16(248, ledIndex(7, 31, Z));
}
void test_straight_wiring() {
  TEST_ASSERT_EQUAL_UINT16(8, ledIndex(0, 1, {false, false, false}));
}
void test_reversals() {
  TEST_ASSERT_EQUAL_UINT16(255, ledIndex(0, 0, {false, true, true}));
  TEST_ASSERT_EQUAL_UINT16(7, ledIndex(0, 0, {true, true, false}));
}
void test_every_layout_uses_each_led_once() {
  // for all 8 combinations of the three flags: the 256 results are 0..255, each once
}
```

- [ ] **Step 3: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_panel_map`
Expected: build error, `panel_map.h` not found. (The first run downloads the native platform.)

- [ ] **Step 4: Implement `ledIndex` in `panel_map.cpp`**

The panel is wired in columns of 8: column = `along`, position in the column = `around`. Apply the two reversals first, then the zigzag (odd columns run backwards).

- [ ] **Step 5: Run the test and see it pass**

Run: `~/.platformio/penv/bin/pio test -e native -f test_panel_map`
Expected: 4 tests, 0 failures.

- [ ] **Step 6: Commit**

```bash
git add .gitignore firmware docs cad spikes
git commit -m "Start the wand firmware: project and panel mapping"
```

---

### Task 2: Colours, frame and the raw byte stream

**Files:**
- Create: `firmware/lib/core/colour.h`, `colour.cpp`, `frame.h`, `wire.h`, `wire.cpp`
- Test: `firmware/test/test_colour/test_main.cpp`, `firmware/test/test_wire/test_main.cpp`

**Interfaces:**
- Consumes: `ledIndex`, `PanelLayout`, the sizes from `config.h`.
- Produces, in `colour.h`:
  `struct Rgb { uint8_t r, g, b; };` `struct Rgbw { uint8_t r, g, b, w; };`
  `Rgb hsv(uint8_t hue, uint8_t sat, uint8_t val);` hue 0 to 255 is once round the colour wheel, in six linear sectors
  `Rgb dim(Rgb c, uint8_t scale);` each channel × scale / 255
  `constexpr uint8_t PALETTE_SIZE = 8;` `Rgb paletteColour(uint8_t index);` hues 0, 20, 42, 85, 128, 160, 192, 224 at full saturation and value; index taken modulo 8
  `uint8_t defaultColourIndex(const uint8_t mac[6]);` `(mac[3] + mac[4] + mac[5]) % 8`
- Produces, in `frame.h`:
  `struct Frame { Rgb px[ALONG][AROUND]; Rgb& at(uint8_t around, uint8_t along); void fill(Rgb c); };` `along` 0 is the handle end
  `struct Star { Rgbw led[STAR_LEDS]; void fill(Rgbw c); };` `led[0]` is the Jewel's centre LED
- Produces, in `wire.h`:
  `enum class Order3 { GRB, RGB, BRG };` `enum class Order4 { GRBW, RGBW };`
  `struct WireFormat { PanelLayout layout; Order3 panel; Order4 star; };`
  `void encodeWire(const Frame& frame, const Star& star, const WireFormat& format, uint8_t out[WIRE_BYTES]);`
  `constexpr WireFormat WIRE_FORMAT = {PANEL_LAYOUT, Order3::GRB, Order4::GRBW};` in `config.h`

- [ ] **Step 1: Write the failing tests**

`test_colour`:

```cpp
void test_hsv_primaries() {
  Rgb red = hsv(0, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, red.r); TEST_ASSERT_EQUAL_UINT8(0, red.g); TEST_ASSERT_EQUAL_UINT8(0, red.b);
  Rgb green = hsv(85, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, green.g); TEST_ASSERT_TRUE(green.r <= 6); TEST_ASSERT_EQUAL_UINT8(0, green.b);
  Rgb blue = hsv(170, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, blue.b); TEST_ASSERT_TRUE(blue.g <= 6); TEST_ASSERT_EQUAL_UINT8(0, blue.r);
}
void test_hsv_grey_and_black() {
  Rgb grey = hsv(40, 0, 100);
  TEST_ASSERT_EQUAL_UINT8(100, grey.r); TEST_ASSERT_EQUAL_UINT8(100, grey.g); TEST_ASSERT_EQUAL_UINT8(100, grey.b);
  Rgb black = hsv(40, 255, 0);
  TEST_ASSERT_EQUAL_UINT8(0, black.r + black.g + black.b);
}
void test_dim() {
  Rgb c = dim({200, 100, 0}, 128);
  TEST_ASSERT_EQUAL_UINT8(100, c.r); TEST_ASSERT_EQUAL_UINT8(50, c.g); TEST_ASSERT_EQUAL_UINT8(0, c.b);
}
void test_palette_has_eight_different_colours_and_wraps() { /* all 8 differ pairwise; paletteColour(8) == paletteColour(0) */ }
void test_default_colour_comes_from_the_address() {
  const uint8_t a[6] = {0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64};
  TEST_ASSERT_EQUAL_UINT8((0x81 + 0xA8 + 0x64) % 8, defaultColourIndex(a));
}
```

`test_wire`:

```cpp
static const WireFormat F = {{true, false, false}, Order3::GRB, Order4::GRBW};
void test_panel_pixels_go_to_their_led_in_wire_order() {
  Frame f; f.fill({0, 0, 0}); Star s; s.fill({0, 0, 0, 0});
  f.at(0, 0) = {1, 2, 3};
  f.at(0, 1) = {4, 5, 6};          // LED 15 in zigzag wiring
  uint8_t out[WIRE_BYTES];
  encodeWire(f, s, F, out);
  TEST_ASSERT_EQUAL_UINT8(2, out[0]); TEST_ASSERT_EQUAL_UINT8(1, out[1]); TEST_ASSERT_EQUAL_UINT8(3, out[2]);
  TEST_ASSERT_EQUAL_UINT8(5, out[45]); TEST_ASSERT_EQUAL_UINT8(4, out[46]); TEST_ASSERT_EQUAL_UINT8(6, out[47]);
}
void test_star_follows_the_panel_with_four_bytes_each() {
  Frame f; f.fill({0, 0, 0}); Star s; s.fill({0, 0, 0, 0});
  s.led[0] = {10, 20, 30, 40};
  s.led[6] = {1, 2, 3, 4};
  uint8_t out[WIRE_BYTES];
  encodeWire(f, s, F, out);
  const uint8_t first[4] = {20, 10, 30, 40}, last[4] = {2, 1, 3, 4};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(first, out + 768, 4);
  TEST_ASSERT_EQUAL_UINT8_ARRAY(last, out + 792, 4);
}
void test_other_orders() { /* Order3::RGB puts {1,2,3} out as 1,2,3; BRG as 3,1,2; Order4::RGBW puts {10,20,30,40} out as 10,20,30,40 */ }
```

- [ ] **Step 2: Run them and see them fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_colour -f test_wire`
Expected: build errors, headers not found.

- [ ] **Step 3: Implement `colour.cpp`, `frame.h` and `wire.cpp`**

- [ ] **Step 4: Run the tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native`
Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add colours, the frame and the raw LED byte stream"
```

---

### Task 3: The power cap

**Files:**
- Create: `firmware/lib/core/power.h`, `power.cpp`
- Test: `firmware/test/test_power/test_main.cpp`

**Interfaces:**
- Produces, in `power.h`:
  `struct PowerModel { uint32_t limitUa; uint32_t idleUaPerLed; uint32_t uaPerChannelFull; };` all in microamps
  `uint32_t estimateUa(const uint8_t* wire, size_t n, const PowerModel& model);` idle for all 263 LEDs plus `uaPerChannelFull × byte / 255` for every byte
  `uint8_t capScale(const uint8_t* wire, size_t n, const PowerModel& model);` the largest scale (0 to 255) that keeps the estimate at or under the limit; 255 if it already is
  `void scaleWire(uint8_t* wire, size_t n, uint8_t scale);` each byte × scale / 255
  `constexpr PowerModel POWER_MODEL = {700000, 1000, 16000};` in `config.h`, with the comment that 1 mA idle and 16 mA per channel are assumed and get measured in Task 4

- [ ] **Step 1: Write the failing test**

```cpp
static const PowerModel M = {700000, 1000, 16000};
static uint8_t wire[WIRE_BYTES];
void test_dark_frame_costs_only_idle_and_is_not_scaled() {
  memset(wire, 0, sizeof wire);
  TEST_ASSERT_EQUAL_UINT32(263000, estimateUa(wire, WIRE_BYTES, M));
  TEST_ASSERT_EQUAL_UINT8(255, capScale(wire, WIRE_BYTES, M));
}
void test_full_white_is_brought_under_the_limit() {
  memset(wire, 255, sizeof wire);
  TEST_ASSERT_EQUAL_UINT32(263000 + 796u * 16000u, estimateUa(wire, WIRE_BYTES, M));
  uint8_t s = capScale(wire, WIRE_BYTES, M);
  scaleWire(wire, WIRE_BYTES, s);
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, M) <= 700000);
  TEST_ASSERT_TRUE(s >= 7);          // and not darker than needed: 437000 / 12736000 * 255 = 8.7
}
void test_a_frame_under_the_limit_is_left_alone() {
  memset(wire, 0, sizeof wire);
  for (int i = 0; i < 20; i++) wire[i] = 255;   // 20 channels full: 20 * 16 mA + 263 mA idle = 583 mA
  TEST_ASSERT_EQUAL_UINT8(255, capScale(wire, WIRE_BYTES, M));
}
void test_cap_holds_after_a_brightness_scale() {
  memset(wire, 255, sizeof wire);
  scaleWire(wire, WIRE_BYTES, 110);
  scaleWire(wire, WIRE_BYTES, capScale(wire, WIRE_BYTES, M));
  TEST_ASSERT_TRUE(estimateUa(wire, WIRE_BYTES, M) <= 700000);
}
void test_limit_below_idle_gives_zero() {
  memset(wire, 255, sizeof wire);
  TEST_ASSERT_EQUAL_UINT8(0, capScale(wire, WIRE_BYTES, {200000, 1000, 16000}));
}
```

- [ ] **Step 2: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_power`
Expected: build error, `power.h` not found.

- [ ] **Step 3: Implement `power.cpp`**

Use 64-bit sums. `capScale` rounds down, then is checked against the estimate of the scaled bytes and lowered by one if rounding in `scaleWire` put it over.

- [ ] **Step 4: Run the tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native -f test_power`
Expected: 5 tests, 0 failures.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add the LED current estimate and cap"
```

---

### Task 4: LED output and the bring-up program (needs a wired wand)

This task ends on real hardware with Tim watching. Tasks 5 to 9 do not wait for it; Task 10 does.

**Files:**
- Create: `firmware/src/hw/led_output.h`, `led_output.cpp`, `firmware/src/hw/battery_adc.h`, `battery_adc.cpp`, `firmware/src/bringup.cpp`
- Modify: `firmware/lib/core/config.h` (the constants this task settles)

**Interfaces:**
- Consumes: `encodeWire`, `capScale`, `scaleWire`, `WIRE_FORMAT`, `POWER_MODEL`.
- Produces, in `hw/led_output.h`:
  `void ledBegin();` `void ledShow(const uint8_t wire[WIRE_BYTES]);`
- Produces, in `hw/battery_adc.h`:
  `void batteryBegin();` `uint16_t batteryReadMv();` the cell voltage in millivolts: the mean of 16 `analogReadMilliVolts(PIN_BATTERY)` readings, times 2

- [ ] **Step 1: Implement `led_output.cpp`**

FastLED is used as a byte pump. Keep a `CRGB raw[266]` (798 bytes; the last two stay 0 and fall off the end of the star). `ledBegin`: `FastLED.addLeds<WS2812B, PIN_LED_DATA, RGB>(raw, 266)`, brightness 255, `setCorrection(UncorrectedColor)`, `setDither(0)`, so FastLED changes no byte. `ledShow` copies the 796 bytes into `raw` and calls `FastLED.show()`.

If FastLED does not build on Arduino core 3.2.0, or the panel flickers in Step 4, keep `led_output.h` as it is and write the body with Adafruit NeoPixel instead: 266 pixels declared `NEO_RGB`, the 796 bytes copied into `getPixels()`, then `show()`. Nothing else in the project touches the LED library.

- [ ] **Step 2: Implement `battery_adc.cpp` and `bringup.cpp`**

`bringup.cpp` repeats four phases, 6 seconds each, sends every frame through `encodeWire`, `capScale` and `scaleWire`, and prints the phase name and `batteryReadMv()` once a second at 115200 baud:

1. **Ends:** the ring at `along` 0 red, the ring at `along` 31 blue, the line `around` 0 green from end to end, everything else off. Star off.
2. **Star:** panel off; the star's seven LEDs all pure red for 1.5 s, then green, blue, white (the W byte only).
3. **Count:** one white pixel walking `around` 0 to 7 on the ring at `along` 0, one step per 0.75 s.
4. **Load:** everything full white, star included (the cap dims it).

- [ ] **Step 3: Build**

Run: `~/.platformio/penv/bin/pio run -e bringup`
Expected: SUCCESS.

- [ ] **Step 4: Flash a wired wand and go through the list with Tim**

Run: `~/.platformio/penv/bin/pio run -e bringup -t upload --upload-port /dev/cu.usbserial-<digits>`

| Seen | Meaning | Change in `config.h` |
|---|---|---|
| Ends: red ring at the handle, blue at the tip, one straight green line | layout right | none |
| Red ring at the tip | panel fed from the other end | `reverseAlong = true` |
| Green line broken into alternate dots | wiring is not zigzag (or the reverse) | flip `zigzag` |
| Ends: handle ring green, not red | panel order is RGB | `Order3::RGB` |
| Star colours in another order than red, green, blue, white | star order differs | `Order4::RGBW` |
| Count: pixel walks the other way round than the next wand | harmless; note it | `reverseAround` if the wands differ |
| Load: current into the panel, measured with a meter | calibrates the model | set `uaPerChannelFull` so the estimate matches |
| Printed battery voltage against a meter on the cell | should agree within 0.05 V | add `BATTERY_MV_TRIM` if not |

Also from the spec's "To verify": the 5V pin reads about 4.6 to 4.7 V on battery, the panel does not flicker, and the board stays cool during the Load phase.

- [ ] **Step 5: Record and commit**

Write what was seen into the spec's "To verify on the first board" list, change `config.h` accordingly, rerun `~/.platformio/penv/bin/pio test -e native` (the tests use their own formats, so they must still pass), then:

```bash
git add firmware docs
git commit -m "Add LED output and the bring-up program; record what the first wand showed"
```

---

### Task 5: Button gestures

**Files:**
- Create: `firmware/lib/core/button.h`, `button.cpp`
- Test: `firmware/test/test_button/test_main.cpp`

**Interfaces:**
- Produces, in `button.h`:
  `enum class ButtonEvent { None, Short, Long, BootRelease };`
  `class Button { public: ButtonEvent update(bool down, uint32_t nowMs); bool bootHold() const; uint32_t heldMs(uint32_t nowMs) const; };`
  `update` is called every frame. `Long` fires once, while still held, when the press reaches `LONG_PRESS_MS`. `Short` fires on release of a shorter press. If the button is already down on the first call, the press is a boot hold: `bootHold()` is true until release, `heldMs` counts from the first call, the release gives `BootRelease`, and no `Short` or `Long` comes from it.
  In `config.h`: `constexpr uint32_t DEBOUNCE_MS = 30, LONG_PRESS_MS = 800;`

- [ ] **Step 1: Write the failing test**

A helper `run(Button&, bool down, uint32_t fromMs, uint32_t toMs)` calls `update` every 5 ms and returns the events it saw, in order, without the `None`s.

```cpp
void test_short_press()            { /* up 0-100, down 100-300, up 300-400 → exactly {Short}, seen at or after 300 */ }
void test_long_press_fires_at_800ms_while_held() { /* down 100-2000 → {Long} seen between 900 and 940; up 2000-2100 → nothing more */ }
void test_ten_second_hold_is_one_long_press()    { /* down 100-10100, then up → exactly {Long} */ }
void test_bounce_is_not_a_press()  { /* down for 10 ms, up for 10 ms, three times → {} */ }
void test_bounce_on_release_does_not_add_a_press() { /* down 100-300, then 5 ms up / 5 ms down chatter for 20 ms, then up → exactly {Short} */ }
void test_held_at_switch_on()      { /* down 0-2500: bootHold() true throughout, heldMs(2000) == 2000, no events; up 2500-2600 → exactly {BootRelease}; bootHold() false */ }
void test_press_after_a_boot_hold_is_normal() { /* after the above, down 3000-3200, up → {Short} */ }
```

- [ ] **Step 2: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_button`
Expected: build error, `button.h` not found.

- [ ] **Step 3: Implement `button.cpp`**

Debounce first (a level counts once it has been stable for `DEBOUNCE_MS`), gestures on the debounced level. The boot hold is decided on the raw level of the first call, so it needs no debounce time.

- [ ] **Step 4: Run the tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native -f test_button`
Expected: 7 tests, 0 failures.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add button gestures"
```

---

### Task 6: Battery levels

**Files:**
- Create: `firmware/lib/core/battery.h`, `battery.cpp`
- Test: `firmware/test/test_battery/test_main.cpp`

**Interfaces:**
- Produces, in `battery.h`:
  `enum class BatteryLevel { Normal, Dim, Warn, Dark };`
  `class Battery { public: BatteryLevel update(uint16_t millivolts); BatteryLevel level() const; };`
  Levels get worse as soon as a reading is below a threshold; they get better only when a reading is `BATTERY_HYSTERESIS_MV` above it. `Dark` never gets better: it lasts until the wand is switched off.
  In `config.h`: `constexpr uint16_t BATTERY_DIM_MV = 3400, BATTERY_WARN_MV = 3300, BATTERY_DARK_MV = 3200, BATTERY_HYSTERESIS_MV = 100;`

- [ ] **Step 1: Write the failing test**

```cpp
void test_levels_going_down() {
  Battery b;
  TEST_ASSERT_TRUE(b.update(3900) == BatteryLevel::Normal);
  TEST_ASSERT_TRUE(b.update(3400) == BatteryLevel::Normal);
  TEST_ASSERT_TRUE(b.update(3399) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3299) == BatteryLevel::Warn);
  TEST_ASSERT_TRUE(b.update(3200) == BatteryLevel::Dark);
}
void test_hovering_at_a_threshold_does_not_flap() {
  Battery b; b.update(3390);
  TEST_ASSERT_TRUE(b.update(3410) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3499) == BatteryLevel::Dim);
  TEST_ASSERT_TRUE(b.update(3500) == BatteryLevel::Normal);
}
void test_warn_recovers_one_step_at_a_time() {
  Battery b; b.update(3250);
  TEST_ASSERT_TRUE(b.update(3399) == BatteryLevel::Warn);
  TEST_ASSERT_TRUE(b.update(3400) == BatteryLevel::Dim);
}
void test_dark_stays_dark() {
  Battery b; b.update(3100);
  TEST_ASSERT_TRUE(b.update(4100) == BatteryLevel::Dark);
}
void test_an_empty_cell_at_switch_on_is_dark_at_once() {
  Battery b;
  TEST_ASSERT_TRUE(b.update(3150) == BatteryLevel::Dark);
}
```

- [ ] **Step 2: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_battery`
Expected: build error, `battery.h` not found.

- [ ] **Step 3: Implement `battery.cpp`**

- [ ] **Step 4: Run the tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native -f test_battery`
Expected: 5 tests, 0 failures.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add battery levels with hysteresis"
```

---

### Task 7: The effect interface and the two clock-driven effects

**Files:**
- Create: `firmware/lib/core/effects/effect.h`, `effects/table.cpp`, `effects/rainbow_spiral.cpp`, `effects/pass_it_on.cpp`
- Test: `firmware/test/test_effects_clock/test_main.cpp`

**Interfaces:**
- Consumes: `Frame`, `Rgb`, `hsv`, `dim`.
- Produces, in `effects/effect.h`:

```cpp
struct Motion { float up; float shake; bool flick; };   // up: +1 tip up, -1 handle up; shake: 0 still to 1 hard
constexpr Motion STAGE1_MOTION = {1.0f, 0.4f, false};   // used until the sensor exists
struct EffectInput {
  uint32_t timeMs;      // the wand's clock (shared between wands from stage 3)
  uint32_t dtMs;        // time since the previous frame
  Motion motion;
  Rgb ownColour;
  uint8_t wandCount;    // 1 in this stage
  uint8_t wandIndex;    // 0 in this stage
};
struct Effect {
  const char* name;
  void (*reset)(uint32_t seed);                       // called when the effect becomes current
  void (*render)(const EffectInput& in, Frame& out);  // fills every pixel
};
extern const Effect EFFECTS[];
extern const uint8_t EFFECT_COUNT;
```

  Each effect file defines `extern const Effect RAINBOW_SPIRAL;` and so on; `table.cpp` lists them in the spec's order. After this task the table holds two effects; Task 8 makes it five: rainbow spiral, fire, liquid light, sparkle, pass it on.

- Behaviour to implement:
  - **Rainbow spiral:** hue at (around, along) is `phase + around × 32 + along × 8`, full saturation and value. `phase = timeMs × 256 / 4000 + tilt`, where `tilt` grows by `(motion.up − 1) × 256 / 4000` per millisecond. So with the tip up it follows the clock exactly, level it stands still, and tip down it runs backwards. `reset` sets `tilt` to 0.
  - **Pass it on:** a cycle is `wandCount × 2000` ms. In this wand's 2000 ms slot (`wandIndex × 2000` into the cycle) a band 10 LEDs long, all the way round, travels from `along` −10 to 32, brightest at its leading edge. Its hue steps by 40 each cycle. Outside the band the wand glows in its own colour at 6 % (`dim(ownColour, 15)`).

- [ ] **Step 1: Write the failing test**

A helper `EffectInput at(uint32_t timeMs)` returns an input with `dtMs` 16, `STAGE1_MOTION`, own colour `{255, 0, 0}`, one wand.

```cpp
void test_rainbow_is_the_same_on_two_wands_at_the_same_time() {
  // two separate reset()+render() runs at at(5000) give identical frames
}
void test_rainbow_winds_around_the_tube() {
  // at at(0): the 8 pixels of ring along=0 are 8 different colours,
  // and pixel (0, 4) equals pixel (1, 0)   (4 along × 8 == 1 around × 32)
}
void test_rainbow_moves() {
  // frames at at(0) and at(500) differ; frames at at(0) and at(4000) are identical
}
void test_rainbow_runs_backwards_tip_down() {
  // reset; render 100 frames with motion.up = -1 and dtMs 16, at timeMs 4016, 4032, … 5600.
  // The last frame matches a fresh reset()+render() at at(2400): 1600 ms *before* the start.
  // Every channel within 8 of the other (the tilt is a float).
}
void test_pass_it_on_alone_loops_every_two_seconds() {
  // frames at at(300) and at(2300) have the same lit rows; brightest row at at(1000) is further along than at at(500)
}
void test_pass_it_on_takes_turns() {
  // wandCount 3: at timeMs 1000 wand 0 has a bright band (some pixel > 100) and wands 1 and 2 have none (all pixels < 40);
  // at timeMs 3000 only wand 1 has it
}
void test_pass_it_on_rests_in_its_own_colour() {
  // wandCount 3, wandIndex 2, timeMs 1000, own colour {255,0,0}: every pixel is {15,0,0}
}
```

- [ ] **Step 2: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_effects_clock`
Expected: build error, `effects/effect.h` not found.

- [ ] **Step 3: Implement the two effects and the table**

- [ ] **Step 4: Run the tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native -f test_effects_clock`
Expected: 7 tests, 0 failures.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add the effect interface, rainbow spiral and pass it on"
```

---

### Task 8: Fire, liquid light, sparkle, and the comfort check

**Files:**
- Create: `firmware/lib/core/effects/fire.cpp`, `effects/liquid_light.cpp`, `effects/sparkle.cpp`
- Modify: `firmware/lib/core/effects/table.cpp` (five effects, in the spec's order)
- Test: `firmware/test/test_effects_live/test_main.cpp`

**Interfaces:**
- Consumes: `Effect`, `EffectInput`, `Motion`, `Frame`, `hsv`, `dim`.
- Produces: `FIRE`, `LIQUID_LIGHT`, `SPARKLE`; `EFFECT_COUNT == 5`.
- Behaviour to implement. All three keep state between frames, advance it in fixed 16 ms steps (at most 8 steps per call, the rest of a long gap is dropped), and draw their random numbers from a small generator seeded in `reset`.
  - **Fire:** a heat value per pixel. Each step: cool every cell a little, let heat drift toward the up end, and light new sparks in the three rows at the low end. Heat maps black → red → orange → yellow → near white. `motion.up < 0` turns the whole thing round so the flames rise toward the handle.
  - **Liquid light:** the liquid fills 45 % of the tube, at whichever end is down. Its surface is a damped spring that is kicked when `motion.up` changes and by `motion.shake`, and it breathes ±1.5 LEDs over 3 s so it is never still. The liquid is the wand's own colour, shifted slowly ±20 in hue along its depth; the surface row is brighter; above it the tube is dark.
  - **Sparkle:** every pixel fades to 80 % each step. New sparks per second: `2 + 150 × shake`, at random pixels, in the wand's own colour, one in five white. With `shake` 0 the sparks are at 25 % brightness.

- [ ] **Step 1: Write the failing test**

Helpers: `runFor(const Effect&, uint32_t ms, Motion m, Frame& last)` resets with seed 1 and renders a frame every 16 ms; `light(const Frame&)` is the sum of all channels; `rowLight(const Frame&, along)` the sum over one ring.

```cpp
void test_fire_burns_at_the_low_end_and_rises() {
  // after 3 s with up = +1: rows 0-7 together are brighter than rows 24-31 together, and rows 0-7 are not dark
  // after 3 s with up = -1: the reverse
}
void test_fire_is_warm() { /* after 3 s: in every lit pixel r >= g >= b */ }
void test_liquid_pools_at_the_low_end() {
  // after 3 s with up = +1, shake 0: rows 0-10 lit, rows 20-31 dark;  with up = -1: rows 21-31 lit, rows 0-11 dark
}
void test_liquid_sloshes_when_tipped() {
  // run 3 s up = +1, then flip to up = -1: within the next 1 s some frame has light in the middle rows 12-19 brighter than at rest
}
void test_sparkle_is_calm_when_still_and_full_when_shaken() {
  // mean light() over 3 s with shake 1 is more than 10 times the mean with shake 0; with shake 0 the frame is never completely full: at least 240 pixels are black in every frame
}
void test_sparkle_uses_the_own_colour() { /* own colour {0,0,255}, shake 1: every lit pixel is blue-only or grey (r == g == b) */ }
void test_a_long_gap_between_frames_is_survived() {
  // for each of the 5 effects: render normally for 1 s, then one frame with dtMs = 5000 and timeMs + 5000, then 1 s more.
  // The call returns, and the last frame is not all white (light() < 255 * 3 * 256)
}
void test_no_effect_flashes_faster_than_three_times_a_second() {
  // for each of the 5 effects, for shake 0.4 and shake 1.0: render 20 s at 16 ms.
  // peak = max light(); a flash is light() rising from below 0.3 * peak to above 0.7 * peak.
  // In every 1 s window there are at most 3 flashes.
}
void test_the_table_is_in_the_spec_order() {
  // EFFECT_COUNT == 5 and the names are "rainbow spiral", "fire", "liquid light", "sparkle", "pass it on"
}
```

- [ ] **Step 2: Run it and see it fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_effects_live`
Expected: link errors for `FIRE`, `LIQUID_LIGHT`, `SPARKLE`.

- [ ] **Step 3: Implement the three effects and extend the table**

- [ ] **Step 4: Run all tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native`
Expected: all tests pass, including the 9 new ones.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add fire, liquid light and sparkle"
```

---

### Task 9: What a wand decides

**Files:**
- Create: `firmware/lib/core/signs.h`, `signs.cpp`, `firmware/lib/core/wand.h`, `wand.cpp`
- Test: `firmware/test/test_signs/test_main.cpp`, `firmware/test/test_wand/test_main.cpp`

**Interfaces:**
- Consumes: `Button`, `ButtonEvent`, `Battery`, `BatteryLevel`, `EFFECTS`, `EFFECT_COUNT`, `STAGE1_MOTION`, `paletteColour`, `defaultColourIndex`, `Frame`, `Star`.
- Produces, in `signs.h`:
  `constexpr uint32_t SIGN_MS = 1000;`
  `void renderTogetherSign(uint32_t tMs, Frame& out);` three white bands, each 4 LEDs long and all the way round, starting centred on `along` 5, 16 and 27 and moving to the middle, where they are one band by `tMs` 1000
  `void renderSoloSign(uint32_t tMs, Frame& out);` one white band that starts 28 LEDs long, centred, and shrinks to 1 LED by `tMs` 1000
- Produces, in `wand.h`:

```cpp
struct Settings { uint8_t effect; bool solo; uint8_t colourIndex; bool colourChosen; };
struct WandInputs {
  uint32_t nowMs;
  bool buttonDown;
  Motion motion;
  int32_t batteryMv;     // a new reading, or -1 when there is none this frame
};
struct WandOutputs { Frame frame; Star star; uint8_t brightness; bool settingsChanged; };
class Wand {
 public:
  Wand(const Settings& saved, const uint8_t mac[6]);
  void tick(const WandInputs& in, WandOutputs& out);
  Settings settings() const;
};
```

  In `config.h`: `constexpr uint8_t BRIGHTNESS_NORMAL = 200, BRIGHTNESS_LOW = 110;` `constexpr uint32_t COLOUR_STEP_MS = 1000;`

- Behaviour of `tick`:
  - **Start:** saved values are used if valid: `effect < EFFECT_COUNT`, `colourIndex < PALETTE_SIZE`. Otherwise effect 0, and the colour from `defaultColourIndex(mac)` with `colourChosen` false. If `colourChosen` is false the colour always comes from the address.
  - **Short press:** next effect, wrapping; the new effect's `reset` is called; `settingsChanged`.
  - **Long press:** toggles `solo`; for the next `SIGN_MS` the frame is the matching sign instead of the effect (the solo sign when it became solo); `settingsChanged`.
  - **Held at switch-on:** while held, the whole panel and the star show `paletteColour(heldMs / COLOUR_STEP_MS)`. On release that colour is saved (`colourChosen` true, `settingsChanged`) and the effect starts.
  - **Otherwise:** the frame is the current effect, rendered with `timeMs = nowMs`, the given motion, one wand.
  - **Star:** the wand's own colour at 50 %, W byte 0, on all seven LEDs.
  - **Battery:** `Normal`: brightness `BRIGHTNESS_NORMAL`. `Dim`: `BRIGHTNESS_LOW`. `Warn`: `BRIGHTNESS_LOW`, and the star is pure red `{255,0,0,0}` for the first 500 ms of every second and off for the rest. `Dark`: the frame is black, the star is off except `led[0]`, which is `{40,0,0,0}` for the first 100 ms of every second; the button does nothing; brightness 255 so the dim red is not scaled away.
  - `settingsChanged` is true only in the frame where a setting changed.

- [ ] **Step 1: Write the failing tests**

`test_signs`. Helper `runs(const Frame&)` counts the separate lit stretches along `around` 0; `litRows(const Frame&)` counts lit rows.

```cpp
void test_together_sign_starts_as_three_bands_and_ends_as_one() {
  Frame f;
  renderTogetherSign(0, f);   TEST_ASSERT_EQUAL_INT(3, runs(f));
  renderTogetherSign(999, f); TEST_ASSERT_EQUAL_INT(1, runs(f)); TEST_ASSERT_TRUE(litRows(f) <= 6);
}
void test_solo_sign_shrinks_to_a_dot() {
  Frame f;
  renderSoloSign(0, f);   TEST_ASSERT_EQUAL_INT(1, runs(f)); TEST_ASSERT_TRUE(litRows(f) >= 24);
  renderSoloSign(999, f); TEST_ASSERT_TRUE(litRows(f) <= 2); TEST_ASSERT_TRUE(litRows(f) >= 1);
}
void test_signs_light_whole_rings() { /* in both signs at tMs 300, every lit row is lit at all 8 positions */ }
```

`test_wand`. Helpers: `MAC = {0xB4,0x8A,0x0A,0x81,0xA8,0x64}`; `step(Wand&, uint32_t& now, bool down, uint32_t ms, int32_t mv = -1)` ticks every 16 ms for `ms`, passing `mv` on the first tick only, and returns the last `WandOutputs` plus whether `settingsChanged` was ever true; `press(Wand&, now, uint32_t holdMs)` is 100 ms up, `holdMs` down, 100 ms up.

```cpp
void test_starts_in_the_saved_effect_and_mode() {
  Wand w({3, true, 5, true}, MAC);
  TEST_ASSERT_EQUAL_UINT8(3, w.settings().effect); TEST_ASSERT_TRUE(w.settings().solo); TEST_ASSERT_EQUAL_UINT8(5, w.settings().colourIndex);
}
void test_out_of_range_settings_fall_back() {
  Wand w({200, false, 99, true}, MAC);
  TEST_ASSERT_EQUAL_UINT8(0, w.settings().effect);
  TEST_ASSERT_EQUAL_UINT8(defaultColourIndex(MAC), w.settings().colourIndex);
  TEST_ASSERT_FALSE(w.settings().colourChosen);
}
void test_short_press_goes_to_the_next_effect_and_wraps() {
  // from effect 4: one press(…, 200) → effect 0, settingsChanged seen once
}
void test_long_press_switches_mode_and_shows_the_sign_for_a_second() {
  // from together: hold 900 ms → settings().solo true; the frame 100 ms later equals renderSoloSign's frame for that moment
  // (whole white rings, nothing else); 1100 ms after the long press fired the frame is the effect again (not only white rings)
  // a second long press → solo false and the together sign
}
void test_holding_at_switch_on_picks_a_colour() {
  // down from the first tick: at 500 ms the whole frame is paletteColour(0); at 2500 ms paletteColour(2);
  // release at 2600 ms → settings().colourIndex == 2, colourChosen true, settingsChanged seen; effect unchanged
}
void test_star_glows_in_the_own_colour() {
  // Wand({0,false,0,true}, MAC), battery 3900: star led[3] == {127 or 128, 0, 0, 0}
}
void test_low_battery_dims_then_blinks_the_star_red() {
  // mv 3900 → brightness 200; mv 3350 → brightness 110, star still own colour;
  // mv 3250 → at nowMs % 1000 == 200 every star LED is {255,0,0,0}; at % 1000 == 700 every star LED is off
}
void test_dark_blanks_the_panel_and_ignores_the_button() {
  // mv 3150 → frame all black; star led[0] == {40,0,0,0} at nowMs % 1000 == 50 and off at 500; led[1..6] always off;
  // a press(…, 200) changes nothing in settings(); a later mv 4000 does not relight the panel
}
```

- [ ] **Step 2: Run them and see them fail**

Run: `~/.platformio/penv/bin/pio test -e native -f test_signs -f test_wand`
Expected: build errors, `signs.h` and `wand.h` not found.

- [ ] **Step 3: Implement `signs.cpp` and `wand.cpp`**

- [ ] **Step 4: Run all tests and see them pass**

Run: `~/.platformio/penv/bin/pio test -e native`
Expected: all tests pass.

- [ ] **Step 5: Commit**

```bash
git add firmware
git commit -m "Add the mode signs and the wand's decisions"
```

---

### Task 10: The main loop, saved settings, and the wand on the bench

**Files:**
- Create: `firmware/src/hw/settings.h`, `settings.cpp`, `firmware/src/main.cpp`

**Interfaces:**
- Consumes: `Wand`, `WandInputs`, `WandOutputs`, `Settings`, `STAGE1_MOTION`, `encodeWire`, `scaleWire`, `capScale`, `ledBegin`, `ledShow`, `batteryBegin`, `batteryReadMv`, the constants in `config.h`.
- Produces, in `hw/settings.h`:
  `Settings settingsLoad();` from NVS namespace `wand`, keys `effect`, `solo`, `colour`, `chosen`; a blank flash gives `{0, false, 0, false}`
  `void settingsSave(const Settings& s);`
  In `config.h`: `constexpr uint32_t FRAME_US = 16667, BATTERY_EVERY_MS = 10000, BATTERY_SETTLE_MS = 5;`

- [ ] **Step 1: Implement `settings.cpp`** with the Arduino `Preferences` class.

- [ ] **Step 2: Implement `main.cpp`**

`setup`: serial at 115200, button pin as `INPUT_PULLUP`, `ledBegin`, `batteryBegin`, a black frame to the LEDs, wait `BATTERY_SETTLE_MS`, take the first battery reading, read the hardware address with `esp_read_mac(mac, ESP_MAC_WIFI_STA)`, build the `Wand` from `settingsLoad()`. Wi-Fi stays off in this stage.

`loop`, once per `FRAME_US`:

1. If `BATTERY_EVERY_MS` has passed since the last reading: send a black frame, wait `BATTERY_SETTLE_MS`, read the battery. This reading goes into this frame's `batteryMv`; other frames pass −1. The first frame passes the reading from `setup`.
2. `wand.tick` with `nowMs = millis()`, `buttonDown = digitalRead(PIN_BUTTON) == LOW`, `STAGE1_MOTION`.
3. `encodeWire` with `WIRE_FORMAT`, `scaleWire` by `out.brightness`, `scaleWire` by `capScale(…, POWER_MODEL)`, `ledShow`.
4. If `out.settingsChanged`: `settingsSave(wand.settings())`.
5. Once a second, print one line: effect name, mode, battery millivolts and level, the cap scale, and frames in the last second.

- [ ] **Step 3: Build and run the host tests once more**

Run: `~/.platformio/penv/bin/pio run -e wand && ~/.platformio/penv/bin/pio test -e native`
Expected: SUCCESS, and all tests pass.

- [ ] **Step 4: Flash the wand and go through the acceptance list with Tim**

Run: `~/.platformio/penv/bin/pio run -e wand -t upload --upload-port /dev/cu.usbserial-<digits>`

- The wand lights within about a second of switching on.
- Short presses step through rainbow spiral, fire, liquid light, sparkle, pass it on, and back to the first.
- A long press shows the solo sign; another shows the together sign.
- Switch off and on: same effect, same mode.
- Hold the button while switching on: the wand steps through eight colours, one a second; release, and the star keeps that colour after the next switch-on.
- The serial line shows 55 to 60 frames a second.
- The printed battery voltage agrees with a meter within 0.05 V.
- No effect is uncomfortable to look at from arm's length in a dim room. If one is, lower `BRIGHTNESS_NORMAL`.
- The blink every 10 seconds for the battery reading is not noticeable. If it is, raise `BATTERY_EVERY_MS`.

- [ ] **Step 5: Run a cell down under supervision** (the spec's deep-discharge check)

With a cell near empty, watch the serial line: the wand dims below 3.4 V, the star blinks red below 3.3 V, the panel goes dark at 3.2 V. Leave it dark with a meter on the cell and note the voltage at which the board cuts out. Record it in the spec's "To verify" list. If it has not cut out by about 2.8 V, stop and tell Tim: the wands then need a hardware cut-off or protected cells.

- [ ] **Step 6: Commit**

```bash
git add firmware docs
git commit -m "Add the main loop and saved settings: stage 1 runs on a wand"
```

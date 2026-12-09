# The M5Stack as the main remote: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The M5Stack Gray on its FACES encoder base becomes the main remote, with real screens and a status ring; the WeMos stays as a backup that does not fight it.

**Architecture:** Everything the remote knows stays in `RemoteModel` (`firmware/lib/core`), under host tests. It gains a view of facts that both remotes draw from, a rule for a second remote, and the ring's colours. The M5Stack gets one new file with screen, knob, buttons and radio.

**Tech Stack:** PlatformIO, Arduino for ESP32 (pioarduino 54.03.20), M5Unified 0.2.x with M5GFX 0.2.x, Unity host tests (`pio test -e native`).

**Spec:** `docs/superpowers/specs/2026-12-09-m5stack-remote-design.md` (with `2026-12-09-m5stack-remote-screens.png` for the look).

## Global Constraints

- The wands are not reflashed. `PROTOCOL_VERSION` stays 3; no message changes.
- The 26 existing tests in `firmware/test/test_remote` pass unchanged after every task. They keep the backup remote the same.
- PlatformIO is `~/.platformio/penv/bin/pio`, always with `--upload-port`. M5Stack: `/dev/cu.usbserial-020135E3`. WeMos: `/dev/cu.usbserial-0001`. `/dev/cu.usbmodem4101` is never flashed.
- No sound. The speaker is not started.
- The board has no extra memory: no full-screen off-screen picture in full colour.
- After every task, what is flashed on the M5Stack is a working remote.

## Review Focus

- The knob panel missing or failing: the remote starts and the three buttons work. (Task 2: the read is skipped when the panel does not answer; checked by building with the address changed.)
- A knob that gives two counts per click: half clicks do not move the marker twice. (Task 1, `test_counts_are_kept_until_they_make_a_click`.)
- A State with values no remote sends (light 7): ignored. (Task 3, `test_a_state_that_makes_no_sense_is_ignored`.)
- A wand that missed one State and still says "dark" after the other remote said "normal": this remote stays at normal. (Task 3, `test_what_another_remote_said_is_not_undone_by_a_wand`.)
- Five or six wands: every wand is on the home screen and has a share of the ring. (Task 4, `test_the_view_has_every_wand`; task 5, `test_six_wands_get_two_lights_each`.)

---

### Task 1: knob counts to clicks

**Files:**
- Create: `firmware/lib/core/knob.h`, `firmware/lib/core/knob.cpp`, `firmware/test/test_knob/test_main.cpp`

**Interfaces:**
- Produces: `class Knob { public: explicit Knob(int countsPerClick); int turn(int counts); }`. `turn` returns whole clicks (negative the other way) and keeps the rest.

- [ ] Tests: `test_one_count_per_click_passes_through`, `test_counts_are_kept_until_they_make_a_click` (2 per click: `turn(1)` is 0, `turn(1)` is 1), `test_the_other_way_is_negative` (`turn(-2)` is -1 with 2 per click), `test_turning_back_uses_up_the_rest` (`turn(1)`, `turn(-1)`, `turn(2)` is 1).
- [ ] Run, see them fail; implement; run, see them pass.
- [ ] Commit.

### Task 2: a working remote on the M5Stack (the five lines, large)

**Files:**
- Create: `firmware/src/remote_m5/main.cpp`
- Modify: `firmware/platformio.ini` (new `[env:remote_m5]`, `extends = esp32`, `build_src_filter = +<remote_m5/> +<hw/radio.cpp>`, `lib_deps = m5stack/M5Unified`), `firmware/lib/core/config.h` (`KNOB_COUNTS_PER_CLICK`, `KNOB_CLOCKWISE`)

**Interfaces:**
- Consumes: `RemoteModel` as it is (`screen`, `key`, `tick`, `onHeartbeat`, `nextOutgoing`), `Knob`, `Button`, `radioBegin`, `radioSend`, `radioTake`.

- [ ] The five lines of `RemoteModel::screen`, each drawn off-screen in a strip 320 wide and pushed only when its text changed. The home line's tab-separated columns are placed as on the WeMos, scaled.
- [ ] Knob panel at 0x5E on `M5.In_I2C`: three bytes each pass; byte 0 as a signed count through `Knob`; byte 1 == 0 is "pressed" through `Button` (short: Press, long: LongPress). A panel that does not answer is skipped.
- [ ] Buttons A, B, C: Left, LongPress (home), Press. Serial keys u, d, l, p, P and the screen as text every two seconds, as on the WeMos. For bring-up: the knob's raw bytes on the serial line whenever they are not at rest, and ring lights 0, 1, 2 lit red, green, blue.
- [ ] Brightness: about a third; a faint glow after 30 s without a turn or press.
- [ ] Verify: `pio run -e remote_m5` builds without warnings from our files; flash; with wand 1 on the desk its line appears on the serial text, and `p`, `p`, `d`, `p` over serial changes the wand's effect (seen in the next lines).
- [ ] Bring-up with Tim: direction, counts per click, press, where lights 0, 1, 2 are. Write the answers into the spec and `config.h`.
- [ ] Commit.

### Task 3: two remotes

**Files:**
- Modify: `firmware/lib/core/remote_model.h`, `firmware/lib/core/remote_model.cpp`, `firmware/test/test_remote/test_main.cpp`, `firmware/src/remote/main.cpp`, `firmware/src/remote_m5/main.cpp`

**Interfaces:**
- Produces: `void RemoteModel::onState(const StateMsg& s, uint32_t nowMs)`; `constexpr uint32_t REMOTE_OWN_CHOICE_MS = 3000`.

- [ ] Tests: `test_a_remote_takes_over_what_another_remote_says` (after `onState({LIGHT_DIM, 2}, 1000)` the next State sent is dim, 2), `test_what_another_remote_said_is_not_undone_by_a_wand` (wand says dark; `onState({LIGHT_NORMAL, 0})`; a later heartbeat saying dark leaves light normal, and State normal is sent), `test_a_choice_on_this_remote_stands_for_three_seconds` (choose dim at 1000; `onState` normal at 2000 is ignored, at 4000 is taken), `test_a_state_that_makes_no_sense_is_ignored` (light 7, or 9 minutes).
- [ ] Run, fail; implement; pass; whole suite green.
- [ ] Both `main.cpp` files hand a State they hear to `onState`. The WeMos inbox holds whole messages instead of heartbeats only.
- [ ] Flash both remotes. Verify over the two serial lines: light set to dim on one shows "Light: dim" in the other's menu within two seconds, and back.
- [ ] Commit.

### Task 4: the facts of a screen

**Files:**
- Modify: `firmware/lib/core/remote_model.h`, `firmware/lib/core/remote_model.cpp`, `firmware/test/test_remote/test_main.cpp`

**Interfaces:**
- Produces:

```cpp
enum class RemoteScreen : uint8_t { Home, Menu, Effects, Wand, Name };
constexpr uint8_t REMOTE_VIEW_ROWS = 12;   // the longest list: five fixed menu rows and six wands
constexpr size_t REMOTE_TEXT = 20;
struct RemoteWandView { char who[4]; uint8_t effect; bool solo; uint8_t pct; uint8_t colour; bool lost; uint16_t lostSeconds; bool low; };
struct RemoteRowView { char name[REMOTE_TEXT]; char value[REMOTE_TEXT]; int8_t colour; bool lost; };  // colour: a palette index, or -1
struct RemoteView {
  RemoteScreen screen;
  char title[REMOTE_LINE];
  int8_t titleColour;                 // the chosen wand's colour on its own screens, or -1
  RemoteRowView rows[REMOTE_VIEW_ROWS];
  uint8_t rowCount, cursor;
  RemoteWandView wands[REMOTE_MAX_WANDS];
  uint8_t wandCount;
  char letter;                        // on the Name screen
  bool wandGone;                      // the Wand screen of a wand that is no longer known
  char sent[REMOTE_LINE];             // what was just sent; empty after REMOTE_FEEDBACK_MS
  bool justSent;                      // within REMOTE_LAMP_SENT_MS
  uint8_t light, autoMinutes;
};
void RemoteModel::view(uint32_t nowMs, RemoteView& out) const;
```

- A text line of a row is: marker, name, and ": value" when there is a value. Wand rows in the menu have name "Wand A", an empty value, the wand's colour and `lost`.

- [ ] Tests: `test_the_view_has_every_wand` (six wands, one lost, one at 19 %: who, effect, solo, pct, colour, lost, lostSeconds, low), `test_the_view_of_the_menu` (eight rows with three wands, names and values as the WeMos shows them, cursor follows the keys, wand rows carry colour), `test_the_view_of_a_wand` (title "Wand C", titleColour, six rows, Colour row carries the colour), `test_the_view_of_the_letter_screen`, `test_the_view_says_what_was_sent_for_two_seconds`.
- [ ] Run, fail; implement `view`; pass.
- [ ] Rewrite `screen` to build its lines from `view`. The 26 old tests pass unchanged.
- [ ] Commit.

### Task 5: the ring's colours

**Files:**
- Create: `firmware/lib/core/remote_ring.h`, `firmware/lib/core/remote_ring.cpp`
- Modify: `firmware/test/test_remote/test_main.cpp`

**Interfaces:**
- Consumes: `RemoteView`.
- Produces: `constexpr uint8_t RING_LIGHTS = 12; void remoteRing(const RemoteView& v, uint32_t nowMs, Rgb out[RING_LIGHTS]);` Light 0 is the first light of the first wand; the board file maps it to the panel's numbering.

- [ ] Tests: `test_three_wands_get_four_lights_each_in_their_colour` (dimmed to `RING_LEVEL` = 25 of 255), `test_six_wands_get_two_lights_each`, `test_five_wands_leave_the_last_lights_dark`, `test_a_lost_wands_share_blinks_red`, `test_a_low_cell_makes_the_first_light_of_the_share_red`, `test_no_wand_one_white_light_goes_round`, `test_all_white_for_a_moment_when_something_is_sent`, `test_dim_is_half_and_dark_is_off`.
- [ ] Run, fail; implement; pass.
- [ ] Commit.

### Task 6: the real screens

**Files:**
- Modify: `firmware/src/remote_m5/main.cpp` (drawing moves to `firmware/src/remote_m5/draw.cpp` and `draw.h` if the file passes 300 lines)

**Interfaces:**
- Consumes: `RemoteModel::view`, `remoteRing`, `paletteColour`, `effectName`.

- [ ] Home: top line, cards (full for up to three wands, half height for four to six), bottom line. Lists: title, rows of 30 px, six to a screen, the marked row as a light bar, values right, colour dots, the bar on the right. Letter screen. Yellow bottom line for what was sent. Colours and proportions from the drawings.
- [ ] Each strip (top line, each card or row, bottom line) is drawn off-screen and pushed only when what it shows changed.
- [ ] The ring: `remoteRing` every pass, mapped with `RING_FIRST` and `RING_CLOCKWISE` from bring-up, one write per light that changed.
- [ ] The remote's own cell in the top line. Brightness: the faint glow also while the light setting is "dark".
- [ ] Verify: builds; flash; serial text unchanged; Tim looks at every screen.
- [ ] Commit.

### Task 7: running time and README

- [ ] From a full cell, the M5Stack on its own with wand 1 near it: note when it stops. Under three hours: the idle screen goes off, the ring level is halved, measure again.
- [ ] README: the M5Stack remote (controls, ring, on and off with the red button), the WeMos as backup, the two-remotes rule, the build and flash commands.
- [ ] Bring `2026-12-01-led-wands-design.md` up to date where it describes the remote.
- [ ] Commit.

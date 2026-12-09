# Remote Menu, Round 2 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** A remote with a home screen in words and a menu (effect, together, light, show, automatic change, and per wand: effect, together, colour, find, name), on radio messages version 2.

**Architecture:** `protocol` goes to version 2 (heartbeat gains name and automatic change, a new State message, seven commands). `Wand` acts on them; `Sync` learns the sisters' names for the show's order; `show.cpp` draws the show. `RemoteModel` is rewritten as a small menu machine that hands the board five lines of text. All in `lib/core`, tested on the Mac.

**Tech Stack:** as round 1.

**Spec:** `docs/superpowers/specs/2026-12-08-gentle-effects-and-remote-menu-design.md`, section "Round 2".

## Global Constraints

- Built on branch `round2` (working copy `.worktrees/round2`), on top of round 1 (`a4e8e15`). `main` stays flashable as round 1 until all four devices are flashed with round 2 in one sitting.
- Version 1 and version 2 do not mix: a device ignores the other version.
- The button always works: no command or state makes a short press, long press or the three-second hold do nothing.
- A wand whose cell is at "dark" ignores Find and Show, as it ignores the other commands today.
- No light flashes faster than three times a second: Find blinks twice a second.
- The remote's screen: 128 pixels wide, five lines, font ArialMT_Plain_10. Home columns are drawn at fixed places, so the model separates them with a tab.
- Host tests and builds as round 1. Nothing is flashed without knowing the board.

## Review Focus

1. **The remote restarted or gone:** a restarted remote follows what the wands say until the parent chooses on it (changed after the code review, see the spec); 60 s without State returns a wand to normal light (Tasks 2 and 4).
2. **A wand that never got the command** (out of range for 90 ms): State repeats every second so light and automatic change arrive late; one-shot commands are simply missed, and the home screen shows the truth from heartbeats (Task 4).
3. **Wands that count the others differently during the show:** the burst is at 7 s on every wand whatever the count (Task 3).
4. **Automatic change when clocks merge or a wand joins late:** the effect comes from the clock, so a joining wand lands on the same effect at the next period at the latest (Task 2).
5. **Keys pressed on a screen whose wand has gone "lost", or with no wand at all:** nothing crashes, commands still go out (Task 4).

---

### Task 1: Protocol version 2

**Files:** `lib/core/protocol.h`, `protocol.cpp`, `test/test_protocol/test_main.cpp`.

**Interfaces (produces):**

```cpp
constexpr uint8_t PROTOCOL_VERSION = 2;
constexpr size_t MESSAGE_MAX = 20;
enum class MsgType : uint8_t { Heartbeat = 1, Pulse = 2, Command = 3, State = 4 };
struct Heartbeat { bool solo; uint32_t clockMs; uint8_t effect; uint16_t change; uint8_t batteryPct;
                   uint8_t colourIndex; uint8_t light; char name; uint8_t autoMinutes; };  // name: 'A'..'Z' or 0
struct StateMsg { uint8_t light; uint8_t autoMinutes; };
enum class Cmd : uint8_t { SetEffect = 1, Together = 2, SetSolo = 3, SetColour = 4, SetName = 5, Find = 6, Show = 7 };
bool validAutoMinutes(uint8_t m);  // 0, 1, 2 or 5
```

- [x] Tests: round trips for all four types; a version 1 message is refused; a State with light 3 or automatic change 4 is refused; a heartbeat name that is not a letter decodes as 0; command numbers 0 and 8 are refused.
- [x] Implement, run, commit.

### Task 2: The wand

**Files:** `lib/core/wand.h`, `wand.cpp`, `sync.h`, `sync.cpp`, `config.h`, `src/hw/settings.cpp`, `test/test_wand/test_main.cpp`, `test/test_sync/test_main.cpp`.

**Interfaces (produces):** `Settings` gains `char name`. `Sync::everyoneCount(nowMs)` and `Sync::everyoneIndex(nowMs, char ownName)`: all wands in range, solo ones too, ordered by letter (unnamed last) then address. `constexpr uint32_t STATE_TIMEOUT_MS = 60000; FIND_MS = 3000; SHOW_MS = 10000;`

- [x] Tests (replacing the three remote tests of today):
  - Set effect to all reaches a solo wand and leaves it solo; to one wand makes it solo; an effect number of 11 is ignored; three copies count once.
  - Set solo on and off; Together; Set colour saves and is in the heartbeat; Set name saves a letter, refuses `'a'` and `'1'`, and is in the heartbeat.
  - State sets light and automatic change, both in the heartbeat; 60 s without State: light back to normal, automatic change kept; a State 59 s after the last keeps dim.
  - Automatic change at 1 minute: no change when switched on; at the next minute of the clock the effect is (clock ÷ 60000) mod 11; a button press in between changes the effect at once and the next minute overrides it; off again: no more changes.
  - Find: for 3 s the panel is all white or all black, at most two whites a second, then the effect again; a short press during it still changes the effect. A dark-cell wand ignores it.
  - Show: lasts 10 s; a press during it changes the effect and the show goes on.
  - Sync: three wands named C, A and unnamed give indexes by letter then address, solo ones counted.
- [x] Implement, run, commit.

### Task 3: The show

**Files:** create `lib/core/show.h`, `show.cpp`, `test/test_show/test_main.cpp`.

**Interfaces (produces):** `void renderShow(uint32_t tMs, uint8_t index, uint8_t count, Frame& frame, Star& star);` takes the effect's picture and changes it into the show's at `tMs` since the command.

- [x] Tests: at 500 ms the picture is about half the effect's; from 1 to 7 s a wand is dark except in its own turns (0.6 s each, in order), when a band climbs; at 7.5 s every wand sparkles (40 or more lit pixels, gold or white) and the star is white, whatever index and count (count 0 too); at 9.5 s the effect is half back; at 10 s untouched; no fast flashing over the ten seconds.
- [x] Implement, run, commit.

### Task 4: The remote's model

**Files:** rewrite `lib/core/remote_model.h`, `remote_model.cpp`, `test/test_remote/test_main.cpp`; `lib/core/effects/names.cpp` and `effect.h` gain `const char* effectName(uint8_t i)`; delete `src/remote/names.h`.

**Interfaces (produces):**

```cpp
enum class RemoteKey { Up, Down, Left, Press, LongPress };
constexpr size_t REMOTE_LINE = 32;
constexpr uint8_t REMOTE_LINES = 5;
class RemoteModel {
 public:
  void onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs);
  void key(RemoteKey k, uint32_t nowMs);
  void tick(uint32_t nowMs);                         // idle 30 s: back to home
  bool nextOutgoing(uint32_t nowMs, Message& out);   // commands three times, State once a second
  void screen(uint32_t nowMs, char lines[REMOTE_LINES][REMOTE_LINE]) const;  // home rows use tabs between columns
  bool onHome() const;
};
```

- [x] Tests: home lines for named, unnamed, solo, lost and low-battery (blinking) wands in letter order, and "no wand heard yet"; every menu line reachable with up, down, press, left; the list scrolls; each choice sends the right command to the right target three times and shows the feedback line for 2 s; Light and Auto change step and go out in the next State; no State while nothing was chosen and the wands say normal and off; a restart takes dim and 2 minutes from a heartbeat, also when a wand that says normal was heard first; long press and 30 s idle go home; the name picker saves on press and not on left; keys with no wand do not crash.
- [x] Implement, run, commit.

### Task 5: Board programs and documents

- [x] `src/remote/main.cpp` draws the five lines (home columns at x = 0, 14, 54 and right-aligned), calls `tick`, passes State and commands on. `src/wand/main.cpp` prints the name and automatic change in its report; settings save the name.
- [x] All host tests pass; wand, bringup and remote build. The older design's remote section is brought up to date.
- [x] Commit.

### Task 6: On the devices (needs Tim)

- [ ] Flash all three wands and the remote in one sitting. Go through the spec's "Round 2 is done when" list.
- [ ] Merge `round2` into `main`, tag `parade`, flash nothing after.

### After the code review (8 December)

- [x] Choosing the effect that is running no longer starts it again from black.
- [x] Find pressed again blinks on in step instead of faster.
- [x] Automatic change acts only on a clock that ran on into the next period; a leap of the clock starts the count again.
- [x] The remote follows the wands until the parent chooses, and sends no "normal, off" that nobody chose.
- [x] A colour or name from the remote is told back at once; the menu marker follows a renamed wand.
- [x] Tests that could not fail were replaced (the show's flash test, the show in the wand, the version check, lines that are cut), and tests were added for two wands that hear each other.

# The M5Stack as the main remote

Written 9 December 2026. The parade is tomorrow, Thursday 10 December. This
adds to `2026-12-01-led-wands-design.md` and
`2026-12-08-gentle-effects-and-remote-menu-design.md`; where they disagree,
this one wins.

## Why

Tim has an M5Stack with a knob base lying around. It has a colour screen four
times the size of the WeMos remote's, a knob that turns and presses, and a
ring of lights. He wants it to be the main remote, with a nicer screen. The
WeMos remote stays as the backup.

## Goals

- The M5Stack does everything the WeMos remote does: the same menu, the same
  commands, the same wands.
- A screen that is pleasant to read in the dark at arm's length: a card per
  wand with its colour and a battery bar, a menu with a clear marker.
- The knob is the main control. The three buttons under the screen are
  enough to go back, go home and choose, so the remote is still of some use
  if the knob panel fails.
- The lights around the knob show at a glance whether every wand is heard.
- Main and backup remote can both be switched on without fighting.

## Not in this work

- The printed ring for the knob. It is a separate job and waits for Tim's
  photo and sizes.
- A case for the M5Stack.
- Sound. The speaker stays silent.
- New menu items or new commands. The menu is the one of 8 December.
- Any change to the wands. They are not reflashed; the protocol stays at
  version 3.
- The M5Stack's motion sensor and compass.

## What would make it a failure

- A wand has to be reflashed the evening before the parade.
- The backup remote stops working, or shows something other than before.
- Two remotes switched on make the wands flip between two light settings.
- The screen flickers, or is so bright that it lights up the parent's face.
- Tim has no working remote tonight. So the work is built in two steps, and
  the first step alone is a usable remote.

## The hardware, as found on 9 December

Found with `spikes/m5stack` on the board itself:

- M5Stack Gray: ESP32-D0WDQ6-V3, 16 MB flash, no extra memory chip, CP2104
  USB chip with serial number 020135E3, address 8C:AA:B5:81:89:04.
  M5Unified reports board 1 (M5Stack) and motion sensor 4 (MPU6886).
- Screen 320×240 in colour. Three buttons under it, A, B and C from left to
  right.
- On the two-wire bus (data GPIO 21, clock GPIO 22) these addresses answer:
  0x75 power chip, 0x68 motion sensor, 0x10 compass, and **0x5E, the FACES
  encoder panel**.
- At rest the panel returns three bytes: 0, 1, 255.
- The Core's power chip reports its cell in four steps; it read 75.
- Before the test was flashed, the board's old contents were saved to
  `.backups/m5stack-8caab5818904-before.bin` (not in the repository).

Checked on the panel on 9 December, with Tim's hand on the knob:

- Byte 0 is how far the knob turned since the last read, as a signed number;
  reading it sets it back to zero. Clockwise is positive, and one click you
  feel is one count.
- Byte 1 is 0 while the knob is pressed and 1 when it is not.
- A light is set by writing four bytes to 0x5E: its number 0 to 11, then
  red, green and blue. Light 0 is at 12 o'clock (away from the parent) and
  the numbers run clockwise: 1 is at 1 o'clock, 2 at 2 o'clock.

The WeMos remote's own small light is on GPIO 16 and lit when the pin is
low; Tim saw it flash on 9 December.

## Approaches

1. **The same five text lines, bigger.** The M5Stack would ask the shared
   part for the five lines of the WeMos screen and draw them in a large font.
   An hour or two, no change to shared code. It looks like the old remote
   enlarged, and cannot show a battery bar or a colour.
2. **Real screens (chosen by Tim).** The shared part hands over the facts
   (the wands, the menu's rows and their values, where the marker is) and
   each remote draws them its own way. The WeMos keeps its five text lines,
   now made from the same facts. More work and a change to shared code under
   its tests.
3. **A separate program for the M5Stack with its own logic.** Rejected: two
   copies of the menu that would drift apart.

Tim chose 2. Claude's call: build it in two steps. Step 1 is approach 1 on
the M5Stack, so there is a working main remote early. Step 2 replaces its
drawing with the real screens.

## What the parent sees

The drawings shown to Tim on 9 December are the reference for the look,
colours included: `2026-12-09-m5stack-remote-screens.png`, and the page they
were made from, `2026-12-09-m5stack-remote-screens.html`, both next to this
document. In words:

**Home.**

```
 3 wands        light normal · auto off        [▮▮▮ ] 75%
 ┌────────────────────────────────────────────────────┐
 │ (A)  snow                                    92%   │
 │      together                            ▬▬▬▬▬▬▬▬▬ │
 ├────────────────────────────────────────────────────┤
 │ (B)  snow                                    17%   │   red bar: low
 │      together                            ▬▬        │
 ├────────────────────────────────────────────────────┤
 │ (C)  lost 12 s                                     │   grey, red text
 │      was: fire, solo                               │
 └────────────────────────────────────────────────────┘
                     press: menu
```

- The top line: how many wands, the light setting, automatic change, and the
  remote's own cell.
- One card per wand, in the order of the WeMos home screen. The round badge
  has the wand's own colour and its letter (or the end of its address).
- The card says the effect by its full name, "together" or "solo", and the
  cell as a number and a bar. Below 20 % the bar and number are red. (The
  WeMos blinks the number instead; that stays.)
- A wand not heard for ten seconds: grey badge, "lost 12 s" in red, and below
  it what it was doing.
- Up to three wands get full cards. With four to six, the cards are half as
  high and lose their second line, so that all fit without scrolling.
- No wand heard yet: one line in the middle, "no wand heard yet".

**Menu, the effect list, one wand.** A title line, then rows of 30 pixels,
six to a screen. Each row has its name on the left and its value on the
right. The marked row is a light bar with dark text. A thin bar on the right
shows where you are in a longer list. A colour's value has a dot in that
colour. The wand's own screen has its badge colour and cell in the title.

**The letter screen.** The letter large in the middle, with an arrow on
either side.

**What was sent.** For two seconds the bottom line turns yellow with dark
text and says what was sent, in the words the WeMos uses.

**The bottom line** otherwise says what the three buttons do: back, home,
choose. On the home screen it says "press: menu".

**Brightness.** Claude's call: the screen runs at about a third of full
brightness. After 30 seconds without a turn or a press it drops to a faint
glow; any turn or press brings it back and also counts as that turn or
press. When the parent has set the wands' light to "dark", the screen stays
at the faint glow and the knob lights are off.

**Running time.** Claude's call: the remote must run three hours on its
cell, as long as the wands are expected to. The radio is always on, and the
board can only tell its cell in four steps, so it cannot warn in time. It is
measured on the desk once step 1 runs: from a full cell, how long until it
stops. If that is under three hours, the idle screen goes off completely
instead of glowing and the ring gets dimmer, and it is measured again.

## The controls

| Control | Does |
|---|---|
| Turn the knob | Moves the marker; one click is one row. On the letter screen, the next or previous letter. |
| Press the knob | Chooses. On home: opens the menu. |
| Hold the knob | Home. |
| Button A | Back one level. |
| Button B | Home. |
| Button C | Chooses, like a press of the knob. |

Changed on 9 December, at Tim's request: on the home screen the three buttons
are shortcuts, and the bottom line names them. A is "everyone together", B is
"the show", C is "the next effect" for all wands. On every other screen they
are back, home and choose as in the table. The home screen's top line now
says "dim" or "dark" and the automatic change, only when they are set.
Claude's calls: which button does what (the left button, which on this board
can see false presses while the radio is on, gets the action that does least
when it happens by itself), and that a button counts only after 40 ms down.

Clockwise moves the marker down. Keys on the serial line (u, d, l, p, P) act
as on the WeMos, and the screen's content is printed as text every two
seconds, so the remote can be tested from the laptop.

## The lights around the knob

Twelve lights. Claude's call:

- The ring is divided among the wands in home-screen order: with three
  wands four lights each, with two six each, with five or six two each. A
  number that does not divide twelve leaves the last lights dark.
- A wand's share shows its own colour, dimmed to about a tenth.
- A lost wand's share blinks red, half a second on and half a second off.
- A wand with a low cell: its share shows its colour, with its first light
  red.
- No wand heard yet: one white light goes round slowly.
- For 300 ms after something was sent, all twelve lights are white (dimmed).
- Light setting "dim": half as bright. "Dark": off.

## Two remotes at once

Today each remote repeats its own light setting and automatic change once a
second, once the parent has chosen them on it. Two remotes with different
settings would make the wands flip.

Claude's call, told to Tim on 9 December: the remote on which the parent last
chose wins, and the other follows.

- A remote now listens for the State message of another remote. When it
  hears one, it takes over that light setting and automatic change, and from
  then on repeats those.
- For three seconds after the parent chooses a light or an automatic change
  on a remote, that remote ignores what other remotes say. This covers the
  moment in which the other remote's old message is still on its way.
- What another remote says counts like a choice made on this remote. From
  then on the wands' heartbeats no longer change this remote's light setting
  or automatic change. (Today a remote on which nothing was chosen takes
  "dim", "dark" or an automatic change from any wand that reports one. Left
  alone, that rule would undo a step back to "normal": a wand that missed
  one State still says "dark", the following remote would take "dark" from
  it and start repeating it.) So a backup that once heard "normal, off" from
  the main remote repeats that until someone chooses otherwise. That is what
  the parent last chose, so it is right.
- A remote that was switched off and on, and hears no other remote, follows
  the wands as it does today.
- Commands (an effect, the show, a colour) need nothing: a wand already tells
  two senders apart (`seen_.isNew` in `wand.cpp` keys on the sender's address
  and the command's number).
- Both remotes get this, so the WeMos is reflashed once.

## How it is built

**Shared part** (`firmware/lib/core`, with host tests, written test first):

- `RemoteModel` gets a way to hand over the facts of the current screen:
  which screen, its title, its rows (name, value, an optional palette colour,
  marked or not), the wands for the home screen (who, effect, together or
  solo, cell, colour, lost and for how long, low), what was just sent, the
  light setting and automatic change.
- `RemoteModel::screen` (the five lines) is rewritten to use those facts. Its
  26 existing tests must pass unchanged; they are what keeps the backup
  remote the same.
- `RemoteModel` gets `onState` for the rule above.
- A function that gives the twelve colours of the knob ring for a moment in
  time, from the same facts.
- A function that turns the knob's counts into steps of one row, so that the
  counts-per-click found in bring-up is one number in `config.h`.

**The M5Stack's own file** (`firmware/src/remote_m5/main.cpp`, new build
`remote_m5` in `platformio.ini`): the screen, the knob panel, the buttons and
the radio. It uses the M5Unified library for the screen, the buttons and the
bus, and the wands' radio code in `firmware/src/hw/radio.cpp` as it is.

- Drawing must not flicker and the board has no extra memory, so a whole
  screen in full colour does not fit off-screen. Each row or card is drawn
  off-screen and put on the screen whole, and only when what it shows has
  changed.
- The knob panel is read every pass of the loop. Its lights are written only
  when a colour changes.
- The panel can be absent or fail: the remote then still starts, and works
  with the three buttons as far as they go.

**The WeMos** (`firmware/src/remote/main.cpp`): hands State messages it hears
to the model. Nothing else changes.

**Left to the builder:** fonts and exact sizes within the drawings, the names
of the new functions and types, how the rows are cached, the version of
M5Unified to pin.

## Order of work

1. **Bring-up on the board:** extend `spikes/m5stack` to print the knob's
   bytes and to light one ring light at a time. Tim turns, presses and looks;
   the three unknowns above are written into this document.
2. **Step 1, a working remote:** build `remote_m5` with the five text lines
   drawn large, knob and buttons working, radio working. Checked against
   wand 1 on the desk: its line appears, an effect chosen on the M5Stack
   changes the wand.
3. **Two remotes:** `onState` in the shared part; both remotes flashed;
   checked with both switched on.
4. **Step 2, the real screens:** the facts from the shared part, the cards
   and rows, the ring.
5. README: the M5Stack remote next to the WeMos one, with how to switch it
   on and off (the red button: once is on, twice quickly is off).

If time runs out after any step, what is flashed at that moment is a working
remote.

## How it is checked

- Host tests for everything in the shared part; the whole suite stays green.
- On the desk with wand 1 (and the others when Tim brings them): every menu
  item once from the M5Stack, with the serial line as witness.
- Tim's eyes for what a laptop cannot see: the screen, the ring, the knob's
  direction and feel.
- A timed run from a full cell (see "Running time").

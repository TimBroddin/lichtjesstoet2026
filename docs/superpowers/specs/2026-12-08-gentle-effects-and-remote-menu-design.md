# Gentle effects and a remote with a menu

Written 8 December 2026. The parade is Thursday 10 December. This adds to
`2026-12-01-led-wands-design.md`; where the two disagree, this one wins, and
the older document is brought up to date when the work is built.

## Why

Three wands exist and work. Tim wants two things before the parade:

1. More effects, and beautiful ones, that never tempt a child to wave or
   shake the wand hard. He is afraid the wands will break.
2. A remote he understands. Today he had to ask how to make the wands run
   in sync, although they do so by default. He asked for a menu, more
   options, and one-letter names for the wands that he sets himself.

## Goals

- Every effect looks its best with calm movement. Moving faster or harder
  never adds anything.
- Eleven effects instead of five, with soft changes between them.
- A remote whose screen says in words what the wands are doing, and a menu
  that reaches every option with up, down, press and left.
- One-letter names set from the remote.
- The battery percentage of each wand on the remote (it is there today; it
  stays, and is checked against a wand running on its cell).

## Not in this work

- Wands that glow when held close together. It needs radio tests that do
  not fit in two days.
- A preview of effects on a computer screen (Tim: skip it).
- The remote's own battery level (Tim meant the wands').
- Showing a wand's letter on the wand itself: the tube is 8 LEDs around,
  so only half a letter would be visible from any side.
- Waking a sleeping wand by radio.
- Locking a wand's button from the remote. It was in the first draft; Tim:
  "they always should be able to press the button".

## What would make it a failure

- Any effect or gesture that is better when the wand is moved fast.
- A button that does nothing when a child presses it. Nothing the remote
  sends may switch the button off.
- A wand that is dark or stuck because the remote was switched off, lost
  or restarted.
- Wands and remote that do not understand each other on Thursday because
  only some of them were flashed.
- Any light that flashes faster than three times a second (the existing
  rule and its test stay).

## Constraints

- Two evenings. The firmware that works today (commit `6d9c2f5`) is tagged
  `parade-fallback` before anything changes, so any wand can be put back in
  a minute.
- The remote has four inputs: up, down, left, press (and a long press).
  "Right" is not connected on its board.
- The remote's screen is 128 × 64 pixels, one colour: five lines of text.
- The power cap dims a full-colour picture to about 7 % of full strength
  (seen on 8 December: the rainbow runs at 17/255). Effects with dark
  between their lights are much brighter per light.
- Decisions stay in `firmware/lib/core` with tests on the computer; the
  board programs only carry data. Tests are written first, as before.
- Each wand is flashed over USB, through the window in its handle once it
  is closed. Wand 2 keeps its exception for swapped sensor wires.

## Approaches

**A. Two rounds (chosen).** Round 1 changes only the wands and leaves the
radio messages as they are, so the remote that works today keeps working.
Round 2 changes the messages and the remote; all three wands and the
remote are flashed together, tested once, and frozen on Wednesday evening.
If round 2 goes wrong, round 1 is still a complete, tested result.

**B. Everything at once.** Less flashing, but one problem on Wednesday
night leaves nothing tested for Thursday.

**C. Names kept in the remote instead of in the wands.** Simpler messages,
but the names are lost when the remote is reflashed and no other device
can know them. Not chosen: the name is stored in the wand and travels in
its heartbeat.

Tim was shown A with the effect list and the menu sketch on 8 December and
raised no objection; his approval of this document is the decision.

---

## Round 1: the wands (radio messages unchanged)

### Movement

What the effects are told about movement changes (`Motion`):

- `up` stays: +1 tip up, −1 handle up. It is now read only from a pull of
  about 1 g that has lasted 0.15 s, so a wand pumped along its length is
  not taken to tip over (found in the code review of 8 December).
- `shake` is replaced by `movement`: 0 when still, 1 at a calm movement
  (a walking sway, a slow swing), and never more than 1. Starting values:
  full at 0.25 g away from plain gravity or at 120 degrees per second of
  turning, whichever is larger. It still rises at once and dies away over
  about 0.6 s. Tuned on a real wand.
- New `twist`: how fast the wand is being turned about its own long axis,
  in degrees per second, signed, smoothed over about 0.1 s. It stops at
  90 degrees per second: twisting faster turns a picture no faster.
- `flick` is removed. New `raise`: true for one frame when the wand comes
  up to pointing at the sky (`up` ≥ 0.8) after having pointed below level
  (`up` ≤ −0.3) for at least 0.2 s. The speed does not matter. At least
  2.5 s between two (first written as 1 s; the code review showed that
  swinging the wand every second then tripled the fireworks, so a raise now
  comes no more often than fireworks go up by themselves).
- The sensor's own zero error (it never reads exactly 1 g and zero turn
  when still) is learnt as the average over about 20 s and held within
  25 degrees per second and 0.1 g. It is not taken from the first reading:
  a wand woken by its button is in a moving hand.
- A wand without a sensor gets `up` 1, `movement` 0.4, `twist` 0, never a
  raise.

Raising the wand does what the flick did: a band of the wand's colour runs
from handle to tip, the star flashes, and the same happens on the sisters'
wands. The flick thresholds in `config.h` go.

### Changes to existing effects

- **Sparkle** twinkles fully by itself: about 25 new sparks a second in
  the wand's colour, one in five white, each fading in and out softly
  instead of snapping on. Movement adds at most half as many again.
- **Liquid light** follows tilt only. Movement adds a small ripple, not
  the hard random pushes of today.
- Rainbow, fire and pass it on are unchanged.

### The star

Effects can now light the star themselves. `render` gets the star as well
as the panel, already filled with today's glow (the wand's colour at half),
so an effect that does not touch it behaves as before. Pulses and the
battery warning are still drawn on top.

### New effects

They come after the existing five, so the numbers of the old ones do not
change. Order: rainbow spiral, fire, liquid light, sparkle, pass it on,
snow, comet, fairy lights, aurora, fireworks, candy cane. Short names for
the remote: rain, fire, liquid, spark, pass, snow, comet, fairy, aurora,
firewk, cane.

| Effect | What you see | What it uses |
|---|---|---|
| Snow | White flakes, about fourteen at a time, drift toward whichever end is low, each at its own speed (4 to 9 LEDs a second) with a little sideways wander. They move smoothly, not LED by LED. Held level they hang almost still. The star twinkles white. | tilt |
| Comet | A bright head, white at the centre and the wand's colour around it, spirals from handle to tip in two seconds with a fading tail of ten LEDs. When it arrives the star flashes in the wand's colour and fades. A new one every three seconds, on the shared clock, so wands that are together launch at the same moment. | clock |
| Fairy lights | About thirty small bulbs at fixed places in red, green, gold, blue and pink. Each breathes at its own pace (1.4 to 3 s) between faint and full, and often comes back in another colour. Bulbs twinkle white for a moment: about one a second on the whole string when the wand is held still, about thirteen a second when it is carried at a walk. Turning the wrist turns the string round the tube, the same way as the candy cane. Raising the wand sends a wave from handle to tip in 0.8 s that lights every bulb white and gives it a new colour, and ends in a flash of the star. The star glows warm white, using its white LED. (Made livelier on 9 December: on a wand the first version was too calm and did not answer to movement.) | movement, twist, raise |
| Aurora | Slow bands of green, teal and violet flow along the tube, with dark between them, never the same twice in a minute. On the shared clock, so wands that are together show the same sky. Twisting the wand turns the bands round the tube. | clock, twist |
| Fireworks | A small gold spark climbs from handle to tip in about a second. At the top the star bursts, white for an instant and then one bright colour fading over a second, while sparks of that colour fall back down the top third of the tube. A rocket goes up by itself every 2.5 to 4.5 s, and raising the wand sends one at once. | raise |
| Candy cane | Red and white stripes wind round the tube and turn slowly (once in six seconds, on the shared clock). Turning the wrist turns the stripes with it. White is kept at about 60 % so the power cap leaves the red strong. | clock, twist |

Looks are described, not specified to the LED: speeds, counts and colours
are starting values that the builder tunes, first on rendered frames on
the computer and then on a wand.

### Soft changes

When the effect changes, the old and the new effect are both drawn for
0.6 s and blended, panel and star alike. Each is brought under the power
cap by itself and then they are mixed, so the fade is even on the LEDs
(mixed before the cap, a full picture was at full strength within 0.1 s). A wand that is switched on or
woken fades in from black over the same time. If the effect changes again
during a fade, the fade starts again from the effect just left.

### Battery percentage

The percentage a wand reports is today a straight line from 3.2 V (0 %) to
4.1 V (100 %). It becomes a small table that follows how a lithium cell
really empties (my call; starting points 4.10 V 100 %, 3.95 V 80 %,
3.80 V 60 %, 3.70 V 40 %, 3.60 V 20 %, 3.45 V 8 %, 3.20 V 0 %).

To check on hardware: a wand on its cell, not on USB, with a freshly
charged cell shows 90 % or more on the remote and the number does not jump
by more than a few points from reading to reading. If it jumps, the wand
averages its last few readings before reporting.

### Round 1 is done when

- All tests pass on the computer and the wand, test and remote programs
  build.
- On one wand, then all three: every effect has been looked at by Tim; no
  effect needs shaking; raising a wand sends a pulse to the others; the
  change between effects is soft; the old remote still controls them.
- The result is tagged `parade-round1`.

---

## Round 2: the remote and the radio

### Radio messages, version 2 (and 3)

The version number in every message goes from 1 to 2. Old and new do not
mix: a device ignores the other version. All four devices are flashed in
one sitting.

Version 3 (9 December, the same day): the star's colour, below. The
heartbeat gains the star's colour and there is one more command, Set star.

**Heartbeat** (from each wand, twice a second) gains:

- `name`: one letter A to Z, or 0 for a wand without a name;
- `autoMinutes`: its automatic change setting, 0 for off.

**State** (new, from the remote, once a second): `light` (normal, dim,
dark), `autoMinutes`. It replaces the repeated light command of today. A
wand takes over whatever the last State said. A wand does not save these
two: switched off and on, it is at normal light, no automatic change.

So that a remote that restarts does not undo what was set: until the
parent chooses a light or an automatic change on it, the remote follows
the wands. It takes "dim", "dark" and a number of minutes from any
heartbeat that says so (the heartbeat already carries `light`), and sends
no State at all while it has nothing but "normal" and "off". Those two say
nothing: a wand switched on a moment ago reports them too. Once the parent
has chosen, the remote's own values count and are sent every second,
"normal" and "off" included.

This replaces the first version (take both values from the first
heartbeat, or start from normal after 3 s without one). The code review of
8 December showed two ways that undid what was set: the first wand heard
had just been switched on, or the wands came into range later than 3 s.

When the remote is gone for longer (switched off, cell empty, out of
range), a wand lets go by itself: after 60 s without a State it returns to
normal light. Automatic change stays as it was set, because it is harmless
and is meant to run unattended. This is my call, made after the design
review asked what should happen; the alternative was that a dark wand
stays dark until it is switched off and on.

**Commands** (from the remote, to one wand or to all, sent three times as
today):

| Command | What the wand does |
|---|---|
| Set effect (number) | Goes to that effect. Sent to all, every wand does, solo ones too. Sent to one wand, that wand also goes solo, because otherwise its sisters would follow it. A wand already on that effect carries on with it and does not start it again. |
| Together | As today: a solo wand rejoins. |
| Set solo (on/off) | That wand leaves or rejoins. |
| Set colour (number) | Takes that colour of the palette of eight and saves it. |
| Set name (letter) | Saves the letter. |
| Set star (0 to 9) | Saves the star's colour: 0 as the effect, 1 to 8 a palette colour, 9 white. |
| Find | Blinks its whole panel and star white twice a second for 3 s, then carries on. Seen even when the light is set to dark (at the dim level). Asked again while it blinks, it blinks on in the same rhythm for 3 s more, never faster. |
| Show | Starts the show (below). |

"Next effect" is no longer sent.

### What the new options do in a wand

- **The button always works.** Short press, long press and the
  three-second hold do what they do today whatever the remote has set:
  with automatic change on, with the light dimmed or dark, and during Find
  and the show (the press takes effect at once; it is seen when the blink
  or the show ends).
- **Automatic change** (off, 1, 2 or 5 minutes). The effect is taken from
  the clock: effect number = (clock ÷ period) modulo eleven. A wand checks
  this when the clock passes into a new period and goes to that effect if
  it is not there already. Wands that are together share the clock, so
  they change at the same moment to the same effect and none is skipped.
  A solo wand uses its own clock. Pressing the button still changes the
  effect until the next period begins. Only a clock that runs on into the
  next period counts. When the clock leaps (a wand joins her sisters, goes
  solo or comes back, or had its lights off) the wand starts counting from
  where it is and takes the group's effect from the heartbeats, so a wand
  that joins does not undo an effect a child chose. Another number of
  minutes from the remote does not change the effect either.
- **Show**, ten seconds, counted from when the command arrives, on every
  wand in range whether together or solo:
  - 0 to 1 s: fade to dark.
  - 1 to 7 s: a white-gold band runs from handle to tip on one wand after
    the other, 0.6 s each, round and round. The order is by letter, then
    by hardware address for wands without one.
  - 7 to 9 s: every wand at once: dense gold and white sparkle, the star
    white.
  - 9 to 10 s: fade back to the effect that was running.
  The burst is at 7 s on every wand whatever the number of wands, so a
  wand that miscounts the others is still in time for it.
- A wand whose cell is at "dark" level ignores Find and Show.
- A colour or a name from the remote is told back in a heartbeat at once,
  so the remote's screen is right before the next press.

### The remote's screen and menu

Keys everywhere: **up and down** move the marker, **press** chooses,
**left** goes back one level. A **long press** goes straight to the home
screen. After 30 s without a key the remote returns to the home screen.

```
Home                      Menu                    Wand A
A snow   together 92%     > Effect: snow          > Effect: snow
B snow   together 88%       Everyone together       Together: yes
C fire   solo     75%       Light: normal           Colour: yellow
                            Show!                    Star: as effect
press: menu                 Auto change: off        Find it
                            Wand A                   Name: A
                            Wand B
                            Wand C
```

**Home.** One line per wand, in order of letter: letter, effect,
"together" or "solo", battery percentage. A wand without a name shows the
last two characters of its address instead of a letter. A wand not heard
for 10 s shows "lost" and for how long. A percentage under 20 blinks.
Press opens the menu. With no wand heard: "no wand heard yet".

**Menu.** Five lines are visible; the list scrolls.

- *Effect* shows what the wands that are together are running, opens the
  list of eleven, and press sends the chosen one to all wands.
- *Everyone together* sends Together to all.
- *Light* and *Auto change* step through their values on each press, and
  the new value goes out with the next State.
- *Show!* sends Show to all.
- One line per wand opens that wand's own menu.

**A wand's menu.** Six lines; the list scrolls like the menu. *Effect*
opens the same list and sends it to that wand only (which makes it solo).
*Together* toggles. *Colour* steps to the next of the eight, shown by name
(red, orange, yellow, green, turquoise, blue, purple, pink). *Star* steps
through "as effect", the eight colours and white (see below). *Find it*
makes it blink. *Name* opens a letter picker: up
and down step through A to Z, press saves, left leaves it unchanged.

**The star's colour** (asked for by Tim on 9 December, with round 2 on
the wands). By default the star is what each effect makes of it ("as
effect"). The parent can give a wand's star a colour of its own: one of
the palette's eight, or white (the star's white LED). The star then has
that colour in every effect. It keeps the effect's brightness, so a
firework still bursts and snow still twinkles, but it never goes below
about a third of full, so a star with a colour of its own is always lit.
The choice is saved on the wand and told back in the heartbeat at once.
It is set from the remote only; the wand's button is unchanged. Find, the
signs, the show and the empty-cell blink still take the star over.

After any choice that sends something, the bottom line says what was sent
for two seconds, for example "snow: all wands". The marked line stays in
the middle of the screen where the list is long enough, so the bottom line
does not cover it.

The remote's old key meanings (left steps the light, long press puts
everyone together) go; both are now menu lines.

### Round 2 is done when

- All tests pass on the computer; wand and remote programs build.
- With all three wands and the remote flashed, Tim has done each of these
  once and seen it work: name the three wands; pick an effect for all; pick
  one for a single wand and see it marked solo; everyone together; dim and
  back; automatic change at 1 minute, watched through two changes, with a
  button press in between that changes the effect at once; find a wand;
  run the show; switch the remote off and on within a minute and see that
  dim and automatic change are still as set; leave the remote off for more
  than a minute with the wands dark, and see them come back to normal.
- The battery check above has been done.
- The result is tagged `parade` and nothing is flashed after that.

## Left to the builder

- The exact numbers of every effect, within the looks described.
- How the menu is held in code, and the wording of the feedback line.
- Whether the percentage needs averaging, after the check.
- Whether the longest home line fits the screen's 128 pixels in the
  current font. If it does not: shorten the effect name, never the words
  "together" and "solo".
- Updating `2026-12-01-led-wands-design.md`, its test list and its
  "to verify" list as each round lands.

# LED wands for the light parade — design

Date: 2026-12-01
Status: approved by Tim on 4 December 2026

Items marked **(call)** were decided by Claude; Tim accepted them with the
document as a whole. Everything else is what Tim said or chose.

## Intent

Tim makes something for the light parade every year. This year it is three
LED "magic wands", one for each of his three daughters. Each wand is an 8×32
LED panel rolled into a tube about 30 cm long. The wands should feel alive:
they respond to how they are moved and to each other.

Previous years ran WLED. This year the firmware is custom, written from
scratch, because writing code is cheap now and custom firmware allows the
motion and wand-to-wand behaviour WLED does not offer.

## Goals

- Three identical wands running identical firmware.
- A button on each wand switches between effects.
- The accelerometer makes effects respond to tilt, shaking and flicks.
- The wands talk over ESP-NOW: they stay in step, and something one girl does
  shows up on her sisters' wands.
- A wand runs for a whole parade on one cell, and a spare cell can be swapped
  in.
- Optional, last in line: a parent's remote that shows the state of each wand
  and can control them (Tim, 3 December: "controlling would be nice if
  possible"). See "The remote".

## Non-goals

- No Wi-Fi network, web page, phone app or over-the-air update.
- No WLED compatibility.
- No microphone and no reaction to sound. Tim dropped it on 2 December: the
  parade is so loud that it would probably make no visible difference.
- No support for other LED layouts than the 8×32 panel (the mapping is
  configurable, see below, but only this panel is tested).

## Anti-goals

These would make the wands a failure even if everything technically works.

- **A wand that needs its sisters.** A wand that is alone or out of radio
  range must still be fully fun by itself. **(call)**
- **Effects that need explaining.** A child should get a good result by
  waving it around, with no gestures to learn. **(call)**
- **Uncomfortable light.** No whole-wand flashing faster than 3 times per
  second (photosensitivity, and it is unpleasant in a crowd), and no
  brightness that dazzles a child holding it at arm's length. **(call)**
- **A damaged cell.** The cells are unprotected, so the firmware must stop
  drawing power before a cell is over-discharged. **(call)**

## Constraints

- **Board:** LilyGO TTGO T-Energy (also sold as T18, V3.0), ESP32-WROVER-B
  according to the shop (the module on Tim's board is marked WROVER-E),
  4 MB flash, 8 MB PSRAM, one 18650 holder, micro-USB charging and a power
  switch. Read from the V3.0 schematic:
  - GPIO16 and GPIO17 are used by the PSRAM and are not available.
  - GPIO35 reads the battery through a 100 k / 100 k divider.
  - GPIO0 is the on-board BOOT button; GPIO5 drives the on-board blue LED.
  - GPIO26 also carries a net named POWER_ON that leads to an unpopulated
    part. Avoid it unless checked on a real board.
  - Schematic: https://github.com/LilyGO/LILYGO-T-Energy/blob/master/t18_v3.0.pdf
- **Cells:** flat-top, unprotected 18650. One in the wand, one spare.
  The schematic shows a 2 A fuse on the cell but no battery protection chip.
- **Panel:** 8×32 flexible addressable LED panel, 256 LEDs, rolled around its
  long axis: 8 LEDs around the tube, 32 along it. Assumed to be WS2812B with
  the usual column-by-column zigzag wiring. **(call — Tim has the panels;
  exact type and wiring not yet confirmed)**
- **Power:** the panel is fed from the board's "5V" header pin. This is
  untried: Tim has never used that pin (said on 4 December), and his 2022
  build fed the panel from the 3V3 pin. What follows about the pin is read
  from the schematic, not measured. On this board the pin is fed by a TP5400 chip that both
  charges the cell and boosts it to 5 V. The boost output passes through the
  power switch and a diode, so the pin sits at roughly 4.6–4.7 V on battery.
  - The TP5400's boost is rated 5 V / 1 A, and the ESP32 runs from the same
    rail. The panel is therefore limited to **700 mA** in firmware, idle
    current included. **(call)**
  - Expected runtime on a 3000 mAh cell: roughly 2 hours flat out at the cap,
    3–4 hours with typical effects. This is an estimate, not a measurement.
  - Fallback if 700 mA proves too dim: feed the panel straight from the cell
    (3.7–4.2 V, about 2 A available). That needs its own switch and a way to
    cut the panel off at low voltage, so it is not part of this design.
- **Deep-discharge backstop:** when the firmware goes dark the panel still
  draws idle current (roughly 0.1–0.25 A for 256 LEDs), so firmware alone
  cannot protect the cell. One secondary source says the TP5400 stops
  boosting below about 3 V, which would cut power to the panel and the ESP32
  together. This is unconfirmed and must be checked on the first board (see
  "To verify").
- **Star:** a star sits on the tip of the wand, lit from below by a 7-LED
  NeoPixel Jewel (Adafruit 2859, 23 mm, RGBW, natural white) that Tim chose.
  It lies flat on top of the shaft with its LEDs facing up into the hollow
  star, and is wired to the output end of the panel, which is at the tip.
  - The Jewel's LEDs take four bytes each (red, green, blue, white); the
    panel's take three. Both are on one data line, so the firmware must send
    256 three-byte pixels followed by 7 four-byte pixels. The colour order of
    the Jewel has to be confirmed on the hardware.
  - The Jewel's current counts toward the 700 mA cap.
- **Sensor (added to the board):** MPU-6050 accelerometer/gyro module on
  I2C.
- **Button:** a plain 16 mm momentary pushbutton without a light (Tim's
  choice on 2 December, replacing the LED buttons he has). Metal, two solder
  pins, normally open, fits a 16 mm hole in a wall of at most 6 mm. With no
  light in the button, status is shown on the wand itself (see "Status").
- **Deadline:** the parade date is not known yet. It is 1 December and these
  parades are usually in December, so assume time is short.

## Approaches

### Hardware

1. **M5Stack StickS3 plus a USB power bank.** Accelerometer and buttons
   built in, no soldering of sensors. But no M5Stack battery,
   built-in or add-on, can power the panel (the best is 300–380 mA at 5 V),
   so the power bank is a separate item on a cable.
2. **A bigger M5Stack (Core2, CoreS3, Fire, PowerHub).** Still too little
   current or capacity for the panel (500 mAh cells), bulky, mostly
   touch-only controls. The PowerHub can nearly power the panel but has no
   sensors and weighs 175 g.
3. **LilyGO T-Energy with an 18650 on board.** One self-contained unit, a
   swappable cell, and a setup Tim has built before. Costs one small sensor
   board and a button to solder per wand, and the panel is limited to about
   700 mA by the board's 5 V converter.

**Chosen: 3.** Tim wanted a pluggable battery on the board and has used this
family of boards in previous years. The older T-Energy is picked over the
T-Energy S3 because it is in stock locally. Tim confirmed this again on
2 December after seeing option 1 worked out: he would rather solder.

### Firmware

1. **WLED with custom usermods.** Rejected by Tim: he wants his own firmware.
2. **ESP-IDF from scratch.** Full control, but more code for the same result.
3. **PlatformIO + Arduino framework + FastLED.** Mature LED driver with a
   built-in power limiter, ESP-NOW and I2S available, quick to iterate.

**Chosen: 3. (call)**

Changed while building (4 December): FastLED is not used. The firmware only
has to send ready-made bytes, because it does the mapping, colour order,
light level and power cap itself, and the stream mixes three-byte and
four-byte LEDs. The Arduino core's own RMT calls send those bytes, with no
LED library.

## Design

### How a wand behaves

**Starting up.** Switch on and the wand lights within about a second, in the
effect and mode it was last in. If other wands are already running, it joins
them within about a second.

**The button.**

- Short press: next effect. In "together" mode all wands follow.
- Long press (about 0.8 s): switch this wand between "together" and "solo".
  Solo is the "not in sync" mode the girls asked for on 3 December. A solo
  wand ignores effect changes from the others and does not send its own, and
  it runs on its own clock, so it is out of step even when it happens to show
  the same effect **(call)**. It still shows and sends flick pulses (below).
- Hold for three seconds: lights off (added 8 December, after Tim found that
  the wand lights up while it charges). The panel and star go black while the
  button is still held, and the board sleeps once it is let go. Any press
  wakes the wand, in the effect and mode it had. The hold passes the long
  press on its way, so the mode switches at 0.8 s and is put back at three
  seconds. This is not a real off: the dark LEDs still draw their idle
  current (estimated 0.1–0.25 A, not measured), so the switch is what saves
  the cell. A sleeping wand does not hear the remote.
- Hold the button while switching on: choose this wand's own colour. The wand
  steps through a palette of colours once per second; releasing the button
  saves the one showing. **(call)**

**Status.** The button has no light, so the wand shows its own state.
**(call)**

- Changing mode: the panel shows a one-second sign. Together: three bands
  that merge into one. Solo: one band that shrinks to a dot.
- Solo mode, afterwards: nothing permanent. A solo wand is recognisable
  because it no longer follows the others.
- Battery low: the star blinks red once per second.

**Own colour.** Each girl has her own colour, stored on her wand. It is used
for her flick pulses and as the accent in some effects. Default before one is
chosen: derived from the board's hardware address, so three fresh wands are
likely to differ.

**Together.** Wands in together mode share the current effect and a common
clock, so animations run in step. Some effects use the clock plus the wand's
position in the group to pass a pattern from wand to wand.

**Reacting.** Raising the wand to the sky after it has pointed below level
sends a bright pulse from the handle to the tip in that wand's colour (until
8 December 2026 this was a flick of the wrist; changed so that nothing rewards
moving the wand fast, see `2026-12-08-gentle-effects-and-remote-menu-design.md`). Every other wand in range then shows the same pulse
in the sender's colour, layered on top of whatever it is doing. This works in
every effect and in both modes.

**Motion.** The wand knows which end points up, whether it is moving (full
at a calm sway, and never more than that), how fast it is being twisted about
its own length, and when it is raised.

**Effects (first set).** **(call — the list is a starting point; adding or
swapping effects must be cheap)**

1. **Rainbow spiral.** A rainbow winds around the tube. Tilt changes its
   speed and direction.
2. **Fire.** Flames rise toward whichever end is up.
3. **Liquid light.** Light pools at the low end and sloshes when the wand is
   tipped.
4. **Sparkle.** Glitter in the wand's own colour that twinkles by itself.
5. **Pass it on.** A wave of colour travels up one wand, then the next, then
   the next, using the shared clock. Alone, it just loops on the one wand.

Six more were added on 8 December 2026 (snow, comet, fairy lights, aurora,
fireworks, candy cane), with a soft fade of 0.6 s between effects. They are
described in `2026-12-08-gentle-effects-and-remote-menu-design.md`.

**The star.** The star glows in the wand's own colour and flashes when a
pulse reaches the tip. Since 8 December 2026 an effect may light the star
itself (snow, comet, fairy lights, aurora, fireworks and candy cane do); one
that does not leaves the glow. Pulses and the battery warning are drawn on
top.

**Battery.** As the cell runs down the wand dims, then the star blinks red,
then the panel goes dark with only one LED of the star blinking dim red, as
the signal to switch off and swap the cell. Suggested thresholds: dim below
3.4 V, warn below 3.3 V, dark at 3.2 V, measured with the panel briefly dark
so the reading is not pulled down by the load. **(call)** The dark state does
not by itself protect the cell; see "Deep-discharge backstop" above.

**Mounting convention.** All three wands are built the same way so the
firmware needs no per-wand calibration: the panel's data-input end is at the
handle, and the MPU-6050 is fixed flat inside the handle with its X arrow
pointing toward the tip. The axis mapping is a constant in one config file.
**(call)**

### If time runs short

The work is ordered so that whatever is finished on parade day is a complete
wand. Each step leaves three working wands. **(call)**

1. Panel, button, effects and battery handling on one wand.
2. Motion.
3. Wand-to-wand: shared effect and clock, then flick pulses.
4. The remote. Dropped without loss if time runs out.

### How the wands talk

- ESP-NOW broadcast on one fixed Wi-Fi channel. No pairing, no stored
  addresses, no leader. Any number of wands can take part; three is what gets
  tested.
- Each message carries a marker and a protocol version so stray traffic and
  future versions are ignored.
- **Heartbeat**, about twice a second from every wand, in both modes: its
  mode, clock, current effect, a change counter, its battery percentage,
  colour, light level, letter and automatic change. Wands
  in together mode take the clock and effect only from heartbeats of other
  wands in together mode. A solo wand's heartbeat exists for the remote.
  **(call)**
  - Clock: a wand that hears a clock ahead of its own jumps forward to it.
    Clocks only move forward, so the group converges on the fastest one.
  - Effect: the change with the highest counter wins; ties are broken by
    hardware address. A wand that switches on late adopts the group's effect
    from the first heartbeat it hears.
- **Effect change**: sent immediately on a button press (and repeated in the
  heartbeat, so a lost packet heals itself).
- **Flick pulse**: sent a few times in quick succession with an id, so a lost
  packet does not lose the pulse and duplicates are shown once.
- A wand that hears nothing carries on by itself and rejoins when it hears the
  others again.

### The remote

Optional and built last. The wands never depend on it: with the remote off,
out of range or never built, they behave exactly as described above.

- **Since 9 December this is the backup remote.** The main remote is an
  M5Stack with a knob; see `2026-12-09-m5stack-remote-design.md`, which also
  has the rule for two remotes switched on at once. The backup has a small
  status light on GPIO 16 (lit when low): one flash every two seconds when
  every wand is heard, two when the screen needs a look, on for a moment when
  something is sent.
- **Hardware:** a board Tim already has: WeMos ESP8266 (ESP-WROOM-02) with an
  18650 holder, a 0.96 inch 128×64 monochrome OLED, a 5-way joystick, a power
  switch and micro-USB charging. Nothing to solder. Found on the board on
  4 December with the test in `spikes/espnow`: ESP8266EX with 4 MB of
  flash behind a CP2102; the OLED answers at 0x3C with data on GPIO 5 and
  clock on GPIO 4; the joystick gives up on GPIO 12, down on 13, left on 0
  and press on 14, each low when pushed. "Right" does nothing: it showed
  on no digital pin (0, 2, 3, 12 to 16), not on the analogue pin, and did
  not restart the board. The remote therefore has four inputs. Left is the pin the chip
  reads at power-on, so holding left while switching on stops it starting.
- **What it shows and does (second version, 8 December):** described in
  `2026-12-08-gentle-effects-and-remote-menu-design.md`, section "Round 2".
  In short: a home screen with one line per wand in words (letter, effect,
  together or solo, battery percentage, or "lost" with the seconds), and a
  menu: effect for all, everyone together, light, the show, automatic
  change, and per wand its effect, together or solo, colour, "find it" and
  its name.
- **Names:** one letter per wand, chosen on the remote and kept in the wand
  itself, so it survives a new remote or new firmware. A wand without a
  letter shows the end of its address.
- **Joystick:** up and down move the marker, a press chooses, left goes
  back one level, a long press goes to the home screen. After 30 seconds
  without a key the remote is on the home screen again.
- **The button always works:** nothing the remote sends makes a wand's
  button do nothing (Tim, 8 December).
- **Commands and solo:** a command from the remote also applies to a wand in
  solo mode. Solo shuts out the sisters, not the parent. **(call)**
- **How commands travel:** like flick pulses: broadcast, sent a few times
  with an id, and carrying the address of the target wand or "all". The
  remote repeats its light level and automatic change about once a second,
  so a wand that is switched on later follows. A remote that is switched
  on follows what the wands say until the parent chooses on it, so it does
  not undo them. A
  wand that has not heard the remote for a minute goes back to normal
  light and keeps the automatic change.
- **Case:** a printed tray and lid, 115 × 36 × 30 mm, with no screws (Tim,
  3 December). The first print was about 1 mm too short for the board; the
  pocket is now 104.1 mm long for the 103.5 mm Tim measured. In the second
  print the board fitted and the screen lined up, but the joystick sat a
  little too far from the screen, the USB socket sat against the far edge
  of its notch, and the lid was very hard to open. The third version
  rescales the positions along the board (they were taken from photos when
  the board was thought to be 102 mm long), which moves the joystick hole
  0.45 mm, the USB notch 1.2 mm and the switch notch 1.3 mm away from the
  screen. It also loosens the lid: 0.2 mm of spring instead of 0.3, 8 mm
  beads instead of 12, 0.05 mm more gap around the rim, and a coin slot
  2.6 mm high (the first was 1.5, too thin for any euro coin). The lid is
  a cap that goes over the upper part of the tray wall and clicks shut on
  four beads; the slot at the screen end takes a coin to lever it off. It
  has openings for the screen, joystick, USB socket and power switch and a
  hole for a lanyard. Drawn in `cad/`: `build-remote-case.ts` regenerates
  `remote-case.sc` and the part files, `build-bambu.ts remote` writes
  `print/remote-case-x1c.3mf`. The third version has not been printed. Its
  lid is drawn to go on the second printed tray as well, so the lid can be
  reprinted alone first. Plate 2 of the same file holds three joystick
  caps (Tim, 3 December): a 10.5 mm disc on a shaft that pushes onto the
  joystick stem from outside. The first caps were wrong: they were drawn
  for a round 3.2 mm stem guessed from the photos. The stem ends in a
  square on a round collar and stays below the lid's surface (Tim's photo
  of 4 December). Tim read the square as 1.1 mm wide and about 1 mm high;
  measured in his photo against the lid's 9.5 mm hole it is about 2.0 mm
  wide. The caps now have a square socket 1.3 mm deep, in four widths: 1.3
  (for Tim's reading) and 2.1, 2.25 and 2.4 mm (for the photo's), marked
  with 1 to 4 dimples under the disc. Not printed yet.
- **Firmware:** a second, small program in the same project, sharing the
  message code with the wands.
- **Radio, tested 4 December:** the WeMos and a T-Energy hear each other's
  ESP-NOW broadcasts in both directions (`spikes/espnow`). Over 13 seconds
  on the desk every message arrived both ways, at about -54 dBm. Settings
  that worked, to be kept in the firmware: channel 1, both boards in
  station mode with Wi-Fi sleep off, unencrypted broadcast to
  FF:FF:FF:FF:FF:FF, the ESP8266 in the "combo" role, the ESP32 on Arduino
  core 3.2.0 (ESP-NOW version 2). The access-point variant of the test was
  not needed. Range was not tested.
  The wands do not change either way.

### Wiring per wand

| From | To |
|---|---|
| Panel 5V (input plug, handle end) | Board "5V" pin |
| Panel GND (input plug) | Board GND |
| Panel DIN (input plug) | GPIO 27, directly |
| Panel output plug (tip end): 5V, GND, DOUT | Jewel PWR, GND, IN |
| MPU-6050 VCC, GND, SDA, SCL | 3V3, GND, GPIO 21, GPIO 22 |
| Button, two pins | GPIO 33 and GND (internal pull-up) |

One board is an exception. On wand 2 (hardware address B4:8A:0A:80:F6:48,
USB serial 5644017567) the sensor's two data wires are soldered the other
way round: the SDA wire is on 22 and the SCL wire on 21. There is nothing in
the house to desolder with, so on 8 December Tim chose to leave the wires and
have the firmware use the two pins swapped on this board only. The list of
such boards is in `firmware/src/hw/imu.cpp`. Every other board must be wired
as in the table; a swap there shows up as "sensor not found", and the test
program then reports that the sensor answers with the wires swapped.

Tim measured the board on 4 December: 91 × 29 mm, and 25 mm high with a
cell in it. His photos show two rows of 20 holes. From the aerial end, on
the chip side, the first row reads GND, 23, 22, TX, RX, 21, GND, 19, 18, 5,
NC, NC, 4, 0, 2, 15, SD1, SD0, CLK, NC, and the second row 3V3, EN, VP, VN,
34, 35, 32, 33, 25, 26, 27, 14, 12, GND, 13, SD2, SD3, CMD, 5V, NC. The
panel's ground goes to the GND between 12 and 13, the sensor's to the GND
next to 21 and the button's to the corner GND next to 23.

The wires are pushed in from the battery side and soldered on the chip
side, where there is no plastic near the pads. They then run toward the
aerial end in the two strips beside the cell holder, each about 5 mm wide,
so they add neither height nor width. The cell is out of the holder while
soldering. `docs/wiring.html` is the picture of this.

The GPIO numbers are a proposal **(call)**. All four are on the board's
headers according to LilyGO's pinout picture (`T18v3.0.jpg` in the same
repository as the schematic). The board has one 5V pin, one 3V3 pin and
three GND pins, so each of the three ground wires gets its own pin. The panel also has a loose red/black power
pair; it stays unconnected, with its ends insulated.

No resistor in the data wire (Tim, 4 December: his earlier builds had
none; an earlier version of this table had one).

No capacitor across the panel's power pads: Tim's earlier builds on this
kind of board ran without one. If a wand resets on bright flashes, adding a
470–1000 µF capacitor there is the first thing to try.

With the panel at about 4.6–4.7 V, the ESP32's 3.3 V data signal is right at
the edge of what the LEDs officially accept. It worked for Tim in previous
years on this kind of board. If the first wand flickers or shows wrong
colours, the first thing to try is what Tim's 2022 build did according to
his write-up (https://broddin.be/the-light-parade/): feed the panel from the
3V3 pin instead. Signal and supply are then at the same voltage, at the
price of less light, and the firmware's 700 mA cap has to come down to
what the board's 3.3 V regulator can give. A level shifter (for example a
74AHCT125) on the data line is the second thing to try.

### Structure of the code

The firmware is split so that everything that can be wrong in an interesting
way is plain logic with no hardware in it, and can be tested on a computer.

- **Hardware-free logic (unit-tested on the host):**
  - Panel mapping: (around, along) → LED index, with settings for zigzag
    wiring and which corner is first.
  - Button gestures: short press, long press, three-second hold, held at
    power-on.
  - Motion: up/down direction, movement, twist and the raise from raw
    accelerometer/gyro samples, with the sensor's zero error taken out.
  - Sync: the clock and effect-change rules, message encode/decode, pulse
    de-duplication.
  - Battery: voltage → normal / dim / warn / sleep, with hysteresis.
  - Effects: each effect is a function of (time, motion, own colour,
    wand count/position) that fills an 8×32 frame. No effect touches hardware.
- **Thin hardware layer:** LED output, I2C sensor read,
  ESP-NOW send/receive, button pin, battery reading, saved settings.
- **Main loop:** read inputs → update sync → render the current effect → add
  the pulse overlay → apply the power cap → apply the light level → show.
  Target 60 frames per second. The light level (normal, low battery, the
  remote's dim and dark) comes after the cap on purpose: the cap alone dims
  a full rainbow to under a tenth, so a level applied before it changes
  nothing you can see.

As built (4 December), in `firmware/`:

- `lib/core/` is the hardware-free logic, with 108 tests that run on the Mac
  (`pio test -e native`). It has no Arduino includes.
- `src/hw/` is the hardware layer for the wand's board; `src/wand/` is the
  wand, `src/bringup/` the test patterns for a freshly wired wand,
  `src/remote/` the remote. PlatformIO environments: `wand`, `bringup`,
  `remote`, `native`.
- All four steps of "If time runs short" were written in one go at Tim's
  request, before any wand was wired. Only the first step has a written
  plan. On 4 December the wand and remote programs ran on the two bare
  boards: the remote listed the wand, changed its effect and light level and
  put it back in together mode.
- The wand runs with parts missing: without a motion sensor it behaves as a
  wand held still and upright, and a cell reading under 2.0 V counts as "no
  cell" and is ignored.
- For testing without a button or joystick, both programs take keys on the
  serial line: the wand `s` (short press), `l` (long press), `o` (the three-second
  hold for lights off) and `r` (the wand being raised); the remote
  `u`, `d`, `l`, `p` and `P` (long press).
- Not yet seen on real LEDs: everything about the panel and star (LED type,
  colour order, wiring pattern, the current model behind the cap).

## Left to the builder

- Changing the GPIO assignments if the board requires it, within the
  constraints above (avoid 16, 17, 26, 35, the boot-strapping pins, and the
  input-only pins for outputs).
- Which accelerometer library to use, or none.
- Message layout and the Wi-Fi channel.
- Thresholds for movement, the raise and the long press, to be tuned on a
  real wand.
- The colour palette.
- Project layout and PlatformIO environment names. A `native` environment for
  host tests is expected.

## To verify on the first board

- The "5V" pin on battery measures about 4.6–4.7 V and the panel lights from
  it without flicker. Half done on 8 December: on the first wand the panel
  and the Jewel light from the 5V pin on a cell, and Tim reports that it
  works. The voltage is not measured (no multimeter in the house).
- The panel's LED type, colour order and wiring pattern. Done on
  8 December: with the firmware's settings as they are, the test program's
  patterns show the right colours on the panel (Tim: "colors match") and the
  Jewel behind it works on the same data wire (Tim: "star works").
- Lights off (three-second hold): built and tested on the computer on
  8 December, not yet run on a board. To check: the LEDs stay black while
  asleep, a press wakes the wand without starting colour picking, and
  whether the cell charges with the lights off and the switch on.
- The board stays cool and the voltage holds with the panel at the 700 mA
  cap.
- Run one cell down under supervision and note the cell voltage at which the
  board cuts out. If it does not cut out by about 2.8 V, the wands need a
  hardware cut-off or protected cells before they go to the parade.
- Before building the remote: one T-Energy broadcasts a message every second,
  and the WeMos board shows what it hears and sends one back. This settles
  the radio in both directions. Done on 4 December: the radio works both
  ways, and the OLED and joystick pins are known (see the remote's
  section).
- The depth of the 16 mm button behind its mounting hole, before the handle
  is designed. The product page gives 15 mm overall and no drawing; about
  13 mm behind the wall is an estimate.

## Physical build

Tim designs and prints the wand. What he has decided:

- A square handle holds the board, cell, sensor and button, with a cap at
  the bottom.
- The LED shaft is clear PETG in two halves that screw together mid-shaft,
  with no separate ring. The bottom half stays on the handle. A darker band
  at the thread is accepted.
- Assembly: roll the panel, slide it into the bottom half, put the top half
  over it and screw the halves together.
- A star screws onto the top of the upper half. The star and its nut are one
  printed piece, so nothing is glued.
- The shaft's bore is 29.5 mm (32 mm outside), down from 32.5 mm, because the
  first print left a seam gap in the rolled panel. Tim tried the fit gauge on
  2 December: the 29.5 mm ring fits and leaves a 2 mm seam gap, which he
  accepts.

What follows from that for the electronics:

- The panel's input end is at the handle; its wires go straight down into
  the handle and never twist.
- The lower shaft half joins the handle with a ring nut and no screws (Tim,
  4 December: he has no M3 bolts and wants nothing to twist the wires). It
  replaces the root plug with an M3 cross bolt.
  - The lower half ends in a flat foot, 42.4 mm across and 3 mm thick, and
    is open at the bottom. It is printed standing on that foot.
  - The handle ends in a neck: a 45 mm two-start screw (same profile as the
    shaft's) around a post 29.2 mm across and 12 mm tall with a 20 mm hole
    through it. The tube goes over the post, the matrix stands on top of the
    post, and the panel's input lead goes down the hole with its plug on.
  - Two lugs on the neck sit in slots in the foot, so the shaft cannot turn.
  - A ring nut, 50 mm across and 14.5 mm tall, is slid over the shaft from
    above (its hole clears the mid joint) and screwed onto the neck. Only
    the nut turns.
  - `handle_neck` and `foot_test` are two short test pieces (the neck on a
    flat base, and the bottom 25 mm of the lower half) to try the joint
    before the long prints. Not printed yet.
  - Pictures: `cad/wand-joint.png` and `cad/wand-joint-cut.png`.
- The handle was drawn on 4 December (Tim: "ok, create the design"), as
  three printed parts. Not printed yet. Pictures: `cad/wand-handle-cut.png`,
  `cad/wand-handle-front.png`, `cad/wand-handle-back.png`.
  - **Handle:** a grip of 38 × 34 mm with rounded corners, the neck on top
    and a screw at the bottom, about 158 mm from bottom rim to the top of
    the post. Inside is one straight cavity of 33.2 × 29.2 mm, open at the
    bottom. Walls are 2.4 mm.
  - **Sled:** a tray for the board with a floor above it for the sensor. The
    board lies chip side down on two ledges, 4 mm above the floor, with the
    cell toward the front of the handle and the aerial end up. Two lips hold
    one long edge; the board is tilted in under them. Everything is wired on
    the bench, then the sled is slid in from the bottom. It has a foot with
    a finger hole to pull it out.
  - **End cap:** screws onto the bottom with the same thread as the nut and
    clamps the sled's foot against the rim. Only the cap turns.
  - **Sensor:** on the sled above the board, in a fenced pocket the size
    of the module (Tim measured 20 × 15 mm; the pocket is 20.6 × 15.6 mm),
    glued or taped down flat. The 20 mm side lies across the sled with the
    pin row next to the main board, which puts the sensor's X axis toward
    the tip. Measured on the first wand's board on 8 December: held still
    with the pin row at the bottom, the test program read +1.03 g on X and
    about 0 on Y and Z; lying flat, chip side up, it read 0.97 g on Z. The
    firmware's axis setting therefore stays as it is. A groove 0.8 mm deep under the
    pin row takes the solder bumps. The first printed sled still has the
    earlier loose square of 22.6 mm; the pocket is in the model since
    4 December and that sled is not reprinted yet. Pictures:
    `cad/fit-test/8-sensor-pocket.png` and `9-sensor-pocket-empty.png`.
  - **Button:** in a 16.2 mm hole in the front wall, 104 mm above the
    model's zero, above the board. Its nut is put on from inside, through
    the 24 mm hole in the neck. The button's depth is still an assumption
    (15 mm behind the inside of the wall); the model then leaves 9.4 mm
    between the button's body and the sensor, drawn 3 mm thick. The
    button's pins and wires take part of that. (An earlier version of this
    line said about 4 mm; the model gives 9.4 mm.)
  - Pictures of how the test pieces go together: `cad/fit-test/`.
  - **USB and switch:** a window of 15 × 8.4 mm in one side wall for the
    micro-USB plug and one of 13 × 7 mm in the other for the switch, both
    just above the cap. Their positions come from Tim's two photos (socket
    12.5 mm and switch 10 mm from the board's bottom end), not from a
    measurement.
  - **Cell:** charged through the USB window. To swap it, unscrew the cap
    and pull the sled; the button's wires and the panel's lead need about
    10 cm of slack for that. The plug piece soldered to the board is about
    20 cm. Each button wire is about 22 cm: the button is mounted in the
    handle before its wires go onto the board (see the assembly order), so
    the wires must reach from the button out of the bottom of the handle to
    the board lying on the sled there, 18 cm in the model plus margin. (All
    from the model, with the hole positions taken from a photo.)
  - **Assembly order** (from the model, not tried; the button's place in it
    is Tim's, 8 December): solder the board, the sensor and the Jewel on
    the bench, without the button's wires, and test them there. Solder the
    two wires to the button on the bench, push their free ends in through
    the button hole and out at the bottom of the handle, drop the nut over
    them with the handle bottom up, hold the nut with a finger through the
    neck and turn the button tight from outside; the free ends turn along,
    so the wires do not twist. Solder the two wires to the board (33 and
    the corner GND) and test the button. Board and sensor onto the sled;
    plug piece up through the handle; cell in, sled in, cap on; matrix into
    the lower shaft half, plug it in above the post, shaft onto the post,
    ring nut on; upper half on; Jewel in its carrier, plugged in, star on.
    `docs/soldering-guide.html` walks through the soldering step by step.
  - Assumed and to be checked on the first print: 20.3 mm from the board to
    the top of the cell (from Tim's 25 mm overall), and the socket and
    switch positions.
  - Test pieces (Tim, 4 December: "if we need test parts to confirm
    dimensions, make those too"). Plate 2 of `cad/print/wand-x1c.3mf` is
    printed before the long prints: the real sled, end cap and nut, plus
    four test pieces. `handle_bottom_test` is the handle from its rim to
    just above the two windows; `handle_button_test` is a 22 mm ring of the
    handle around the button hole; `handle_neck` and `foot_test` are the two
    sides of the nut joint. Together they check: the board in the sled, the
    socket and switch behind their windows, the cap's and the nut's thread,
    board and cell passing through the cavity, and the button with its nut
    and its distance to the sensor. The two handle pieces are cut from the
    handle's own model, so what they show holds for the handle.
- Wires are soldered straight into the holes of the board and the sensor.
  No pin headers on either: headers add about 9 mm of height and wires
  pushed onto pins shake loose.
- The upper shaft half rotates during assembly while the panel does not, so
  the panel is banded or rolled on a core to stop it being dragged round.
- The Jewel sits in a printed carrier that rests on the shaft's top rim, so it
  stays with the shaft. No wires enter the star top, which screws on and off
  freely.
- A CAD model of the shaft halves, star top and Jewel carrier is in `cad/`
  (`build-wand.ts` regenerates `wand-tube-star.sc`).
- The button sits above the board where there is depth for it.

The printed parts themselves are outside this document.

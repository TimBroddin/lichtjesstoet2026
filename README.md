# Lichtjesstoet 2026: three LED magic wands

Three light-up wands for a light parade ("lichtjesstoet") on 10 December 2026,
one for each of three sisters. Each wand is an 8×32 LED panel rolled into a
clear printed tube, with a lit star on top. The wands react to how they are
held, run in step with each other over radio, and can be watched and steered
from a parent's remote, which can be built in two ways.

Everything is in this repository: the firmware, the wiring, the printed
parts, the [bill of materials](docs/bom.md) and the design documents.

<p align="center">
  <img src="docs/img/wand.png" alt="The shaft and star of a wand, as drawn" height="440">
  &nbsp;&nbsp;&nbsp;&nbsp;
  <img src="docs/img/handle-cut.png" alt="The handle cut open: the board with its cell, the motion sensor above it and the button" height="440">
</p>

<p align="center"><sub>Left: the shaft and the star. Right: the handle cut open, with the board and its cell (green and blue), the motion sensor and the button (red).</sub></p>

## Contents

- [What a wand does](#what-a-wand-does)
- [The parent's remote](#the-parents-remote)
- [Parts](#parts)
- [Wiring](#wiring)
- [Printed parts](#printed-parts)
- [Firmware](#firmware)
- [How the wands talk](#how-the-wands-talk)
- [Where things are](#where-things-are)

## What a wand does

Switch it on and it lights within about a second, in the effect it was last in.

**The button**

| Press | What happens |
|---|---|
| Short | Next effect. Wands that are "together" all follow. |
| Long (0.8 s) | This wand switches between "together" and "solo". A solo wand goes its own way. |
| Hold 3 s | Lights off. Any press wakes the wand again. The LEDs still draw a little current, so the power switch is what saves the cell. |
| Hold while switching on | Choose this wand's own colour: it steps through eight colours, one a second, and keeps the one showing when the button is let go. |

**Movement.** A motion sensor in the handle tells the wand which end points
up, whether it is moving, and how fast it is being twisted. Calm movement is
enough: the effects are already at their best at a walking sway, and shaking
a wand harder adds nothing. Raising a wand to the sky sends a band of its
colour from handle to tip, and the same band runs up the other wands.

**Together.** Wands that are together share the effect and a common clock, so
their animations run in step. There is no leader and no pairing. A wand that
is alone, or out of range, carries on by itself.

**Effects.** Eleven, with a soft fade of 0.6 s from one to the next.

| Effect | What you see | Reacts to |
|---|---|---|
| Rainbow spiral | A rainbow winds round the tube. | tilt: speed and direction |
| Fire | Flames rise toward whichever end is up. | tilt |
| Liquid light | Light pools at the low end and follows the wand as it tips. | tilt |
| Sparkle | Glitter in the wand's own colour that twinkles by itself. | a little more when moving |
| Pass it on | A wave of colour travels up one wand, then the next, then the next. | the shared clock |
| Snow | White flakes drift toward the low end. The star twinkles white. | tilt |
| Comet | A bright head spirals from handle to tip with a fading tail, and the star flashes when it arrives. | the shared clock |
| Fairy lights | About thirty small coloured bulbs that breathe and twinkle. | movement, twist, raising |
| Aurora | Slow bands of green, teal and violet. | the shared clock, twist |
| Fireworks | A spark climbs the tube and the star bursts in colour. Raising the wand sends one up at once. | raising |
| Candy cane | Red and white stripes wind round the tube. | the shared clock, twist |

**The cell.** As the cell runs down the wand first dims, then the star blinks
red, then the panel goes dark and one LED of the star blinks dim red: time to
switch off and swap the cell. The limits are 3.4 V, 3.3 V and 3.2 V.

No light on a wand ever flashes faster than three times a second.

## The parent's remote

The remote can be built in two ways. Both show the same wands, have the same
menu and send the same commands, so one of them is enough. This build has
both: the M5Stack is the one in use and the WeMos is the spare.

| | Option 1: M5Stack with a knob | Option 2: WeMos with a joystick |
|---|---|---|
| Screen | 320×240, colour: a card per wand | 0.96 inch, one colour: five lines of text |
| Control | A knob that turns and presses, and three buttons | A 5-way joystick |
| Lights | Twelve colour lights around the knob | One small light |
| Case | Its own. A [knob to print](#printed-parts) if the original is lost | [Printed](#printed-parts) |
| Firmware | `remote_m5` | `remote` |

The wands never depend on a remote: with it off, lost or out of range they
behave exactly as described above. Nothing a remote sends can switch a wand's
button off.

### Option 1: the M5Stack with a knob

An M5Stack Gray on the FACES base with the encoder panel.

<p align="center"><img src="docs/img/m5-remote-screens.png" alt="Drawings of the M5Stack remote's screens: a card per wand on the home screen, the menu, one wand's menu, and the ring of lights around the knob" width="640"></p>

| Control | Does |
|---|---|
| Turn the knob | Moves the marker. On the letter screen: the next or previous letter. |
| Press the knob | Chooses. On the home screen: opens the menu. |
| Hold the knob | Home. |

The three buttons under the screen, whose meaning is on the bottom line:

| Button | On the home screen | On every other screen |
|---|---|---|
| Left | Everyone together. | Back one level. |
| Middle | The show. | Home. |
| Right | The next effect, on all wands. | Chooses, like a press of the knob. |

The home screen has a card per wand in the wand's own colour, with its effect,
together or solo, and its cell as a number and a bar. Below 20 % the bar is
red. A wand not heard for ten seconds turns grey and counts the seconds. The
top line says "dim" or "dark" and the automatic change when they are set.

The twelve lights around the knob are divided among the wands. Each wand's
share shows its colour. A lost wand's share blinks red, and a low cell makes
the first light of the share red. With no wand heard, one white light goes
round. All lights flash white when something is sent.

The screen dims after 30 seconds without a turn or a press. The red button on
the side switches the M5Stack on with one press and off with two quick ones.

### Option 2: the WeMos with a joystick

A small ready-made board with a screen, a joystick and a cell holder, in a
printed case. It shows the same things as five lines of text.

<p align="center"><img src="docs/img/remote-case.png" alt="The WeMos remote's printed case, with the screen opening and the joystick cap" width="380"></p>

**Up and down** move the marker, a **press** chooses, **left** goes back one
level, and a **long press** goes straight to the home screen. Its small light
gives one short flash every two seconds while every wand is heard, two flashes
when the screen needs a look (a wand is lost, a cell is low, or no wand is
heard), and stays on for a moment when something is sent.

```
Home                      Menu                     Wand A
A snow   together 92%     > Effect: snow           > Effect: snow
B snow   together 88%       Everyone together        Together: yes
C fire   solo     75%       Light: normal            Colour: green
                            Show!                    Star: as effect
press: menu                 Auto change: off         Find it
                            Wand A                   Name: A
                            Wand B
                            Wand C
```

### What both show and do

**Home** shows every wand: its letter, effect, together or solo, and the
cell's level in percent. A wand that has not been heard for ten seconds is
shown as lost.

**The menu**, for all wands at once:

| Line | What it does |
|---|---|
| Effect | Opens the list of eleven and sends the chosen one to every wand. |
| Everyone together | Puts every wand back in "together". |
| Light | Normal, dim or dark. The buttons keep working on a dark wand. |
| Show! | Ten seconds: a band of light runs from wand to wand, then all sparkle at once. |
| Auto change | Off, or a new effect every 1, 2 or 5 minutes, on all wands at the same moment. |
| Wand A, B, C | Opens that wand's own menu. |

**A wand's menu:**

| Line | What it does |
|---|---|
| Effect | Sends an effect to this wand only, which makes it solo. |
| Together | Yes or no. |
| Colour | The wand's own colour, one of eight. |
| Star | The star's colour: as the effect lights it, one of the eight colours, or white. |
| Find it | The wand blinks white for three seconds. |
| Name | A letter from A to Z. It is stored in the wand. |

The light level and the automatic change are not saved in the wands. A wand
that hears nothing from the remote for a minute returns to normal light by
itself, so a remote that is switched off or lost never leaves a wand dark.

### With both remotes

Each remote repeats the light level and the automatic change once a second.
When both are on, the one on which you last chose wins and the other takes its
setting over. That only works while they hear each other. Keep the spare
switched off until it is needed: a remote that is switched on later takes the
light level and the automatic change from the wands, so nothing changes when
it comes on.

## Parts

Per wand:

| Part | Notes |
|---|---|
| [LilyGO T-Energy (ESP32-WROVER)](https://www.tinytronics.nl/en/development-boards/microcontroller-boards/with-wi-fi/lilygo-ttgo-t-energy-esp32-wrover-with-18650-battery-holder) | Holder for one 18650 cell, charger, 5 V boost, power switch and micro-USB on the board. |
| [8×32 WS2812B flexible LED panel](https://www.tinytronics.nl/en/lighting/matrix/ws2812b-digitale-5050-rgb-led-matrix-32x8-flexible) | 256 LEDs. Rolled along its length: 8 LEDs around the tube, 32 along it. |
| [Adafruit NeoPixel Jewel, RGBW (2859)](https://www.digikey.be/en/products/detail/adafruit-industries-llc/2859/5878436) | 7 LEDs under the star. |
| [MPU-6050 module](https://www.tinytronics.nl/en/sensors/acceleration-rotation/mpu-6050-accelerometer-and-gyroscope-3-axis-module-3.3v-5v) | Accelerometer and gyroscope. |
| [16 mm metal push button](https://www.tinytronics.nl/en/switches/manual-switches/push-buttons-and-switches/metal-push-button-16x15mm-reset) | Momentary, two solder pins. |
| [18650 cell, flat top](https://www.tinytronics.nl/en/power/batteries/18650/molicel-18650-li-ion-battery-3500mah-10a-inr18650-m35a) | One in the wand, one spare. |
| [JST-SM 3-pin cable](https://www.tinytronics.nl/en/lighting/led-strips/accessories/jst-sm-3p-compatible-extension-cable-30cm) | Cut in two: one half plugs into the panel's input, the other into its output. |

For the remote, one of two:

| Option | Parts |
|---|---|
| 1 | An M5Stack Gray on the FACES base with the [encoder panel](https://docs.m5stack.com/en/faces/Faces_Encoder): a knob that turns and presses, with twelve colour lights around it. |
| 2 | A ready-made WeMos ESP8266 board with an 18650 holder, a 0.96 inch OLED and a 5-way joystick, and an 18650 cell. |

Nothing is soldered on either.

**[Bill of materials: docs/bom.md](docs/bom.md)** has the full order list
with shops, quantities and prices: about €200 for three wands.

## Wiring

![Schematic of one wand](docs/img/wand-schematic.svg)

- **One data line.** The panel and the Jewel are on the same data wire, the
  Jewel behind the panel. The firmware sends 256 LEDs of three bytes each
  (green, red, blue) and then 7 LEDs of four bytes each (green, red, blue,
  white).
- **Power.** The panel is fed from the board's 5V pin, which comes from the
  boost converter on the board (rated 1 A). The firmware therefore keeps the
  panel and the Jewel together under 700 mA, by dimming each frame as far as
  needed.
- **Nothing extra.** There is no resistor in the data wire, no capacitor
  across the panel and no level shifter. The three wands run fine like this.
  If a panel flickers, a 74AHCT125 level shifter on the data wire is the
  first thing to try.
- **The panel's loose power pair** (a red and a black wire next to the plugs)
  stays unconnected, with its ends insulated.
- **The cell voltage** is read on GPIO 35 through a divider that is already on
  the board.

The same nine wires on the real board:

![Which hole on the board each wire goes into](docs/img/board-holes.svg)

The wires are pushed in from the battery side and soldered on the chip side,
then run beside the cell holder toward the shaft. There are no pin headers:
they add height and wires pushed onto pins shake loose.

Step-by-step soldering pages are in `docs/` as HTML files; open them in a
browser: `soldering-guide.html` (the whole wand, in order),
`soldering-joint.html` and `soldering-flat-tip.html` (how to make one joint)
and `wiring.html`.

**One wand is different.** On one of the three boards the sensor's SDA and SCL
wires were soldered the other way round. The firmware uses the two pins
swapped on that one board, which it knows by its hardware address (the list is
in [`firmware/src/hw/imu.cpp`](firmware/src/hw/imu.cpp)). A new wand should be
wired as drawn.

**The remote** needs no wiring, whichever of the two it is. What the firmware
uses on the WeMos board (option 2):

| On the board | Pin |
|---|---|
| OLED (SSD1306, address 0x3C) | SDA on GPIO 5, SCL on GPIO 4 |
| Joystick up, down, left, press | GPIO 12, 13, 0, 14, low when pushed |
| Joystick right | not connected on this board |
| The small light | GPIO 16, lit when the pin is low |

And on the M5Stack (option 1), where the screen and the three buttons are
handled by the M5Unified library:

| On the board | How it is reached |
|---|---|
| Encoder panel | Address 0x5E on the Core's own bus (SDA on GPIO 21, SCL on GPIO 22) |
| The knob | Reading three bytes: how far it turned since the last read (signed, clockwise is positive), then 0 while it is pressed |
| A light around the knob | Writing four bytes: its number 0 to 11 (0 is at 12 o'clock, clockwise), then red, green, blue |

## Printed parts

The wand is printed in eight parts and goes together without screws or glue.

| Part | What it is |
|---|---|
| Handle | A square grip that holds the board, cell, sensor and button, with the USB socket and power switch behind two windows. |
| Sled | A tray for the board and the sensor. It is wired on the bench and slid into the handle from the bottom. |
| End cap | Screws onto the bottom of the handle and holds the sled in. |
| Lower and upper shaft | A clear tube in two halves that screw together mid-shaft. The rolled panel sits inside. |
| Ring nut | Clamps the lower shaft onto the handle. Only the nut turns, so the panel's wires never twist. |
| Jewel carrier | Holds the Jewel on top of the shaft, LEDs facing up. |
| Star | Hollow, screws onto the top of the shaft. No wires go into it. |

<p align="center"><img src="cad/wand-joint-cut.png" alt="The joint between handle and shaft, cut open: the shaft's foot clamped onto the handle's neck by the ring nut" width="520"></p>

<p align="center"><sub>The joint between the handle and the shaft, cut open. More pictures are in <code>cad/</code> and <code>cad/fit-test/</code>.</sub></p>

The shaft and the star are clear PETG, about 110 g per wand.

| File | What is in it |
|---|---|
| [`cad/print/wand-x1c.3mf`](cad/print/wand-x1c.3mf) | Bambu Studio project for the X1 Carbon: plate 1 the clear shaft parts, plate 2 the fit tests with the sled, cap and nut, plate 3 the handle. |
| [`cad/print/remote-case-x1c.3mf`](cad/print/remote-case-x1c.3mf) | The case of the WeMos remote (option 2): plate 1 the tray and the lid, plate 2 four joystick caps with different socket widths. |
| [`cad/print/knob-x1c.3mf`](cad/print/knob-x1c.3mf) | A knob for the M5Stack's encoder panel (option 1), for when the original is lost, and a strip of four test sockets to find the one that holds on the shaft. |
| `cad/print/*.3mf` | Each part as a file of its own. |

The models are SolidCraft designs (`.sc`), and each is written by a script, so a dimension is changed in the script and the model is
built again:

```sh
bun cad/build-wand.ts          # the shaft, star, handle and their part files
bun cad/build-remote-case.ts   # the WeMos remote's case
bun cad/build-knob.ts          # the knob for the M5Stack's encoder panel
bun cad/build-bambu.ts         # print/wand-x1c.3mf (needs Bambu Studio)
bun cad/build-bambu.ts remote  # print/remote-case-x1c.3mf
bun cad/build-bambu.ts knob    # print/knob-x1c.3mf
```

## Firmware

Written from scratch with [PlatformIO](https://platformio.org) and the Arduino
framework, with no LED library: the firmware does the panel mapping, colour
order, power cap and light level itself and sends the finished bytes.

```
firmware/
  lib/core/      everything a wand or the remote decides: effects, motion,
                 button, battery, sync, radio messages. No hardware in it.
  src/hw/        the wand's hardware: LEDs, sensor, radio, cell, saved settings
  src/wand/      the wand
  src/bringup/   test patterns for a freshly wired wand
  src/remote_m5/ the remote, option 1 (M5Stack)
  src/remote/    the remote, option 2 (WeMos)
  test/          tests for lib/core, run on the computer
```

All decisions are in `lib/core` and are tested on the computer; the programs
for the boards only carry data between the hardware and that code.

```sh
cd firmware
pio test -e native                                            # the tests
pio run -e bringup -t upload --upload-port /dev/cu.usbserial-XXXX   # first, on a new wand
pio run -e wand    -t upload --upload-port /dev/cu.usbserial-XXXX
pio run -e remote_m5 -t upload --upload-port /dev/cu.usbserial-XXXX   # the remote, option 1 (M5Stack)
pio run -e remote  -t upload --upload-port /dev/cu.usbserial-XXXX     # the remote, option 2 (WeMos)
```

Always give the port. With several boards plugged in, PlatformIO otherwise
picks one itself.

**Bring-up.** The `bringup` program checks a freshly wired wand without the
rest of the firmware: it marks the two ends of the panel, walks one pixel
round the tube, runs the star through red, green, blue and white, lights
everything white to load the cell, and turns everything green while the button
is held. It prints the cell voltage and the motion sensor's readings once a
second.

**Testing without hands.** Both programs take keys on the serial line
(115200 baud). The wand: `s` short press, `l` long press, `o` the three-second
hold, `r` the wand being raised. Both remotes: `u`, `d`, `l`, `p` and `P` (long
press), and they print their screen as text every two seconds. The wand prints
its state once a second. The M5Stack remote also prints at its start how many
minutes its last run of ten minutes or more lasted, which is how its running
time on the cell is measured, and takes `a`, `b` and `c` for its three buttons.

Settings that may need changing on another build (pins, panel layout, colour
order, the power cap, battery limits, motion thresholds) are together in
[`firmware/lib/core/config.h`](firmware/lib/core/config.h).

## How the wands talk

![Three wands and the remote on one radio channel](docs/img/radio.svg)

- Each wand broadcasts a heartbeat twice a second. Wands that are together
  take the effect and the clock from each other's heartbeats: a clock that is
  ahead wins, so the group settles on the fastest one, and the newest effect
  change wins.
- A wand that is switched on late takes over the group's effect from the first
  heartbeat it hears.
- A raised wand's pulse and the remote's commands are sent three times with an
  id, so a lost packet loses nothing and a repeat is shown once.
- A remote repeats the light level and the automatic change once a second,
  so a wand that is switched on later follows. A second remote that hears this
  takes the setting over.
- Every message starts with a marker and a version number. A device ignores
  messages of another version, so wands and remotes that are to work together
  are flashed with the same version of the messages.

## Where things are

| Path | What |
|---|---|
| `firmware/` | The firmware for the wands and both remotes, with its tests. |
| `cad/` | The models, the scripts that write them, pictures, and the print files in `cad/print/`. |
| [`docs/bom.md`](docs/bom.md) | The bill of materials: what was ordered, where, and for how much. |
| `docs/*.html` | Wiring and soldering pages. |
| `docs/superpowers/specs/` | The design documents: what was decided, why, and what was measured on the way. |
| `docs/superpowers/plans/` | The build plans that came out of the designs. |
| `spikes/espnow/` | The first radio test between a wand's board and the remote's board. |
| `spikes/m5stack/` | The test that identified the M5Stack and its knob panel. |

The wands follow an earlier build from 2022, which ran WLED:
[the light parade](https://broddin.be/the-light-parade/).

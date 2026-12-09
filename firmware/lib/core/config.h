// Everything about a wand that may need changing once it is on the bench.
#pragma once
#include "panel_map.h"
#include "power.h"
#include "sizes.h"
#include "wire_bytes.h"

// ---- pins on the T-Energy (never 16, 17 or 26) ----
constexpr int PIN_LED_DATA = 27;
constexpr int PIN_BUTTON = 33;   // to GND, internal pull-up
constexpr int PIN_BATTERY = 35;  // the cell through a 100 k / 100 k divider
constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;

// ---- the lights. Assumed until the bring-up program has run on a wand ----
constexpr PanelLayout PANEL_LAYOUT = {true, false, false};
constexpr WireFormat WIRE_FORMAT = {PANEL_LAYOUT, Order3::GRB, Order4::GRBW};
// 700 mA for panel and star together. 1 mA per dark LED and 16 mA per channel
// at full are assumptions, to be measured with the bring-up program.
constexpr PowerModel POWER_MODEL = {700000, 1000, 16000};
// Light levels, as a share of what the power cap allows (255 = all of it).
constexpr uint8_t BRIGHTNESS_NORMAL = 255;
constexpr uint8_t BRIGHTNESS_LOW = 140;        // battery getting low
constexpr uint8_t BRIGHTNESS_REMOTE_DIM = 60;  // the remote's "dim"

// ---- the button ----
constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t LONG_PRESS_MS = 800;
constexpr uint32_t OFF_PRESS_MS = 3000;   // held this long: lights off
constexpr uint32_t COLOUR_STEP_MS = 1000;  // colour picking: one colour a second

// ---- the cell ----
constexpr uint16_t BATTERY_DIM_MV = 3400;
constexpr uint16_t BATTERY_WARN_MV = 3300;
constexpr uint16_t BATTERY_DARK_MV = 3200;
constexpr uint16_t BATTERY_HYSTERESIS_MV = 100;
constexpr uint16_t BATTERY_ABSENT_MV = 2000;  // below this there is no cell (running from USB)
constexpr uint32_t BATTERY_EVERY_MS = 10000;
constexpr uint32_t BATTERY_SETTLE_MS = 5;

// ---- motion: the sensor lies with its X arrow toward the tip ----
// Only a pull of about 1 g that has lasted this long is read as gravity.
constexpr uint32_t GRAVITY_CALM_MS = 150;
// Movement is already full at a calm sway, so nothing is gained by shaking.
constexpr float MOVEMENT_FULL_G = 0.25f;     // this far from plain gravity
constexpr float MOVEMENT_FULL_DPS = 120.0f;  // or turning this fast
// Twisting faster than this turns a picture no faster.
constexpr float TWIST_MAX_DPS = 90.0f;
// A raise: the tip comes up to the sky after having pointed below level for
// a moment. No more often than fireworks go up by themselves, so swinging
// the wand again and again brings nothing extra.
constexpr float RAISE_UP = 0.8f;
constexpr float RAISE_FROM = -0.3f;
constexpr uint32_t RAISE_LOW_MS = 200;   // how long it must have pointed below level
constexpr uint32_t RAISE_GAP_MS = 2500;
// The sensor's own zero error is never larger than this.
constexpr float REST_GYRO_MAX_DPS = 25.0f;
constexpr float REST_G_MAX = 0.1f;       // away from 1 g

// ---- radio ----
constexpr uint8_t RADIO_CHANNEL = 1;
constexpr uint32_t HEARTBEAT_MS = 500;
constexpr uint32_t PEER_TIMEOUT_MS = 3000;  // a wand not heard this long is not in the group
constexpr uint8_t REPEATS = 3;              // pulses and commands are sent this often
constexpr uint32_t REPEAT_GAP_MS = 30;

// ---- the main remote's knob (FACES encoder panel), as found on 9 December ----
constexpr int KNOB_COUNTS_PER_CLICK = 1;  // counts the panel reports for one click you feel
constexpr int KNOB_CLOCKWISE = 1;         // 1 or -1: the sign of the panel's count when turned clockwise
// The panel's light 0 is at 12 o'clock and its numbers run clockwise.
constexpr int RING_FIRST = 0;             // the panel's number of the light at 12 o'clock
constexpr int RING_CLOCKWISE = 1;         // 1 or -1: which way the panel's numbers run

// ---- the remote's extras ----
constexpr uint32_t STATE_TIMEOUT_MS = 60000;  // no State from the remote this long: back to normal light
constexpr uint32_t AUTO_JUMP_MS = 1000;  // the clock moving more than this between two frames is a jump, not time passing
constexpr uint32_t FIND_MS = 3000;            // "find it": blink white this long
constexpr uint32_t FIND_BLINK_MS = 500;       // twice a second
constexpr uint32_t SHOW_MS = 10000;

// ---- timing ----
constexpr uint32_t FADE_MS = 600;     // one effect into the next, and black into the first
constexpr uint32_t FRAME_US = 16667;  // 60 frames a second

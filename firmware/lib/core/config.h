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
constexpr float FLICK_DPS = 400.0f;         // turn rate that counts as a flick
constexpr float FLICK_RELEASE_DPS = 150.0f; // it must drop below this before the next one
constexpr uint32_t FLICK_GAP_MS = 400;

// ---- radio ----
constexpr uint8_t RADIO_CHANNEL = 1;
constexpr uint32_t HEARTBEAT_MS = 500;
constexpr uint32_t PEER_TIMEOUT_MS = 3000;  // a wand not heard this long is not in the group
constexpr uint8_t REPEATS = 3;              // pulses and commands are sent this often
constexpr uint32_t REPEAT_GAP_MS = 30;

// ---- timing ----
constexpr uint32_t FRAME_US = 16667;  // 60 frames a second

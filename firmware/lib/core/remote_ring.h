// The twelve lights around the main remote's knob, as colours.
//
// The ring is divided among the wands in home-screen order. A wand's share
// shows its own colour, dimmed. A lost wand's share blinks red. A low cell
// makes the first light of the share red. No wand heard: one white light goes
// round. All white for a moment when something was sent. Light setting "dim":
// half as bright; "dark": off.
#pragma once
#include <cstdint>

#include "colour.h"
#include "remote_model.h"

constexpr uint8_t RING_LIGHTS = 12;
constexpr uint8_t RING_LEVEL = 25;          // of 255
constexpr uint32_t RING_BLINK_MS = 500;     // a lost wand: this long red, this long off
constexpr uint32_t RING_STEP_MS = 250;      // no wand: the white light moves this often

// Light 0 is the first light of the first wand; the board maps it to the panel.
void remoteRing(const RemoteView& v, uint32_t nowMs, Rgb out[RING_LIGHTS]);

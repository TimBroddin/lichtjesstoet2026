// Turns the raw state of a pushbutton into gestures.
#pragma once
#include <cstdint>

enum class ButtonEvent { None, Short, Long, Off, BootRelease };

class Button {
 public:
  // Call every frame. Long fires once, while still held, when the press
  // reaches LONG_PRESS_MS. Off fires once, also while still held, when the
  // same press reaches OFF_PRESS_MS, so a press that long gives Long and then
  // Off. Short fires on release of a shorter press. A button that is already
  // down on the first call is a "boot hold": it gives no Short, Long or Off,
  // and BootRelease when it is let go.
  ButtonEvent update(bool down, uint32_t nowMs);
  bool bootHold() const { return boot_; }
  // How long the current press has lasted.
  uint32_t heldMs(uint32_t nowMs) const { return stable_ ? nowMs - pressedAt_ : 0; }

 private:
  bool started_ = false;
  bool stable_ = false;   // the debounced level
  bool lastRaw_ = false;
  bool boot_ = false;
  bool longFired_ = false;
  bool offFired_ = false;
  uint32_t changedAt_ = 0;
  uint32_t pressedAt_ = 0;
};

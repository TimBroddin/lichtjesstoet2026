#include "button.h"

#include "config.h"

ButtonEvent Button::update(bool down, uint32_t nowMs) {
  if (!started_) {
    started_ = true;
    stable_ = lastRaw_ = boot_ = down;
    changedAt_ = pressedAt_ = nowMs;
    return ButtonEvent::None;
  }
  if (down != lastRaw_) {
    lastRaw_ = down;
    changedAt_ = nowMs;
  }
  if (lastRaw_ != stable_ && nowMs - changedAt_ >= DEBOUNCE_MS) {
    stable_ = lastRaw_;
    if (stable_) {
      pressedAt_ = changedAt_;
      longFired_ = offFired_ = false;
    } else if (boot_) {
      boot_ = false;
      return ButtonEvent::BootRelease;
    } else if (!longFired_) {
      return ButtonEvent::Short;
    }
  }
  if (stable_ && !boot_ && !longFired_ && nowMs - pressedAt_ >= LONG_PRESS_MS) {
    longFired_ = true;
    return ButtonEvent::Long;
  }
  if (stable_ && !boot_ && !offFired_ && nowMs - pressedAt_ >= OFF_PRESS_MS) {
    offFired_ = true;
    return ButtonEvent::Off;
  }
  return ButtonEvent::None;
}

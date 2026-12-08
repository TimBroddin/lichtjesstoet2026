// Everything a wand decides, once per frame, with no hardware in it.
#pragma once
#include <cstdint>

#include "battery.h"
#include "button.h"
#include "effects/effect.h"
#include "frame.h"
#include "protocol.h"
#include "pulses.h"
#include "sync.h"

// What a wand remembers while switched off.
struct Settings {
  uint8_t effect;
  bool solo;
  uint8_t colourIndex;
  bool colourChosen;  // false: the colour comes from the hardware address
};

struct Received {
  uint8_t from[6];
  Message msg;
};

constexpr uint8_t TX_MAX = 4;

struct WandInputs {
  uint32_t nowMs;
  bool buttonDown;
  Motion motion;
  int32_t batteryMv;    // a new reading of the cell, or -1 when there is none this frame
  const Received* rx;   // what the radio heard since the last frame
  uint8_t rxCount;
};

struct WandOutputs {
  Frame frame;
  Star star;
  uint8_t brightness;    // scale for frame and star, applied after the power cap
  bool settingsChanged;  // true in the frame where something to save changed
  Message tx[TX_MAX];    // what to broadcast
  uint8_t txCount;
  // The button was held for OFF_PRESS_MS: frame and star are black from here
  // on, and the board may go to sleep. It stays true until the wand restarts.
  bool sleep;
};

class Wand {
 public:
  Wand(const Settings& saved, const uint8_t mac[6]);
  void tick(const WandInputs& in, WandOutputs& out);
  Settings settings() const { return settings_; }
  BatteryLevel batteryLevel() const { return battery_.level(); }
  uint8_t light() const { return light_; }
  uint8_t wandCount(uint32_t nowMs) const { return sync_.wandCount(nowMs); }

 private:
  void startEffect();
  void nextEffect();
  void setSolo(bool solo, uint32_t nowMs);
  void onReceived(const Received& r, uint32_t nowMs, bool dark);
  Rgb ownColour() const { return paletteColour(settings_.colourIndex); }

  uint8_t mac_[6];
  Settings settings_;
  Button button_;
  Battery battery_;
  Sync sync_;
  Pulses pulses_;
  RecentIds seen_;
  bool changed_ = false;
  bool first_ = true;
  uint32_t lastMs_ = 0;
  uint32_t pickMs_ = 0;        // how long the button has been held at switch-on
  bool signOn_ = false;
  bool asleep_ = false;
  bool holdSwitchedMode_ = false;  // this press already switched solo/together
  uint32_t signStartMs_ = 0;
  uint8_t light_ = LIGHT_NORMAL;
  int32_t batteryMv_ = -1;
  uint32_t starts_ = 0;        // counts effect starts, for their random seed
  uint16_t pulseId_;
  PulseMsg pulseOut_ = {0, {0, 0, 0}};
  uint8_t pulseLeft_ = 0;
  uint32_t pulseNextMs_ = 0;
};

// Turns the cell voltage into what the wand should do about it.
#pragma once
#include <cstdint>

enum class BatteryLevel { Normal, Dim, Warn, Dark };

class Battery {
 public:
  // A level gets worse as soon as a reading is below its threshold, and better
  // only when a reading is BATTERY_HYSTERESIS_MV above it. Dark never gets
  // better: it lasts until the wand is switched off.
  BatteryLevel update(uint16_t millivolts);
  BatteryLevel level() const { return level_; }

 private:
  BatteryLevel level_ = BatteryLevel::Normal;
};

// For the remote: 0 at BATTERY_DARK_MV, 100 at 4100 mV, along the curve of a
// real cell in between.
uint8_t batteryPercent(uint16_t millivolts);

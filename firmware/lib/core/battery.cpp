#include "battery.h"

#include "config.h"

BatteryLevel Battery::update(uint16_t mv) {
  if (level_ == BatteryLevel::Dark) return level_;
  const BatteryLevel reading = mv <= BATTERY_DARK_MV   ? BatteryLevel::Dark
                               : mv < BATTERY_WARN_MV ? BatteryLevel::Warn
                               : mv < BATTERY_DIM_MV  ? BatteryLevel::Dim
                                                      : BatteryLevel::Normal;
  if (reading > level_) {
    level_ = reading;
    return level_;
  }
  if (level_ == BatteryLevel::Warn && mv >= BATTERY_WARN_MV + BATTERY_HYSTERESIS_MV) level_ = BatteryLevel::Dim;
  if (level_ == BatteryLevel::Dim && mv >= BATTERY_DIM_MV + BATTERY_HYSTERESIS_MV) level_ = BatteryLevel::Normal;
  return level_;
}

uint8_t batteryPercent(uint16_t mv) {
  if (mv <= BATTERY_DARK_MV) return 0;
  if (mv >= 4100) return 100;
  return (uint8_t)((uint32_t)(mv - BATTERY_DARK_MV) * 100 / (4100 - BATTERY_DARK_MV));
}

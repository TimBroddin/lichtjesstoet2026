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

// How a lithium cell empties under a light load, as points with straight
// lines between them. The lowest point is where the wand goes dark.
struct CurvePoint {
  uint16_t mv;
  uint8_t percent;
};
static const CurvePoint CURVE[] = {{BATTERY_DARK_MV, 0}, {3450, 8}, {3600, 20}, {3700, 40}, {3800, 60}, {3950, 80}, {4100, 100}};
static const int CURVE_POINTS = sizeof CURVE / sizeof CURVE[0];

uint8_t batteryPercent(uint16_t mv) {
  if (mv <= CURVE[0].mv) return 0;
  for (int i = 1; i < CURVE_POINTS; i++) {
    if (mv > CURVE[i].mv) continue;
    const CurvePoint& lo = CURVE[i - 1];
    const CurvePoint& hi = CURVE[i];
    return (uint8_t)(lo.percent + (uint32_t)(mv - lo.mv) * (hi.percent - lo.percent) / (hi.mv - lo.mv));
  }
  return 100;
}

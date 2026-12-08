#include "battery_adc.h"

#include <Arduino.h>

#include "config.h"

void batteryBegin() {
  // The first read sets the pin up as an analogue input. Asking for the
  // attenuation before that only logs an error on this Arduino core.
  analogRead(PIN_BATTERY);
  analogSetPinAttenuation(PIN_BATTERY, ADC_11db);
}

uint16_t batteryReadMv() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  return (uint16_t)(sum * 2 / 16);  // the pin sees half the cell: 100 k / 100 k
}

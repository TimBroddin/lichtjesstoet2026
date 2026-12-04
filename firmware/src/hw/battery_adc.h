// Reads the cell voltage.
#pragma once
#include <cstdint>

void batteryBegin();
// Millivolts at the cell. Take it with the LEDs dark, or the load pulls it down.
uint16_t batteryReadMv();

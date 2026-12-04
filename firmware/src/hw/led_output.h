// Sends the raw LED bytes down the data line.
#pragma once
#include <cstdint>

#include "sizes.h"

void ledBegin();
void ledShow(const uint8_t wire[WIRE_BYTES]);

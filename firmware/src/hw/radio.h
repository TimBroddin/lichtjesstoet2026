// ESP-NOW broadcast, as proven in spikes/espnow.
#pragma once
#include "wand.h"

bool radioBegin();
void radioSend(const Message& m);
// Moves what was heard since the last call into `out`; returns how many.
uint8_t radioTake(Received* out, uint8_t max);

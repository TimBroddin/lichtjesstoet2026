// The one-second signs the panel shows when the mode changes.
#pragma once
#include "frame.h"

constexpr uint32_t SIGN_MS = 1000;

// Three white bands that merge into one.
void renderTogetherSign(uint32_t tMs, Frame& out);
// One white band that shrinks to a dot.
void renderSoloSign(uint32_t tMs, Frame& out);

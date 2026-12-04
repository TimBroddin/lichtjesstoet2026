#include "effect.h"

// Kept apart from the table so the remote can show names without linking the effects.
static const char* const SHORT_NAMES[] = {"rain", "fire", "liq", "spar", "pass"};

const char* effectShortName(uint8_t i) { return i < 5 ? SHORT_NAMES[i] : "?"; }

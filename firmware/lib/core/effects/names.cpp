#include "effect.h"

// Kept apart from the table so the remote can show names without linking the effects.
static const char* const SHORT_NAMES[] = {"rain",  "fire",  "liquid", "spark",  "pass", "snow",
                                          "comet", "fairy", "aurora", "firewk", "cane"};

const char* effectShortName(uint8_t i) { return i < 11 ? SHORT_NAMES[i] : "?"; }

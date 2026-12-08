#include "effect.h"

// Kept apart from the table so the remote can show names without linking the effects.
static const char* const SHORT_NAMES[] = {"rain",  "fire",  "liquid", "spark",  "pass", "snow",
                                          "comet", "fairy", "aurora", "firewk", "cane"};

const char* effectShortName(uint8_t i) { return i < 11 ? SHORT_NAMES[i] : "?"; }

// The names as the remote's menu shows them.
static const char* const NAMES[] = {"rainbow", "fire",         "liquid light", "sparkle",   "pass it on", "snow",
                                    "comet",   "fairy lights", "aurora",       "fireworks", "candy cane"};

const char* effectName(uint8_t i) { return i < 11 ? NAMES[i] : "?"; }

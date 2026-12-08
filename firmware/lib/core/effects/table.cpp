#include "effect.h"

// The order the button steps through. New effects go at the end: wands tell
// each other the number.
const Effect* const EFFECTS[] = {&RAINBOW_SPIRAL, &FIRE,  &LIQUID_LIGHT, &SPARKLE,   &PASS_IT_ON, &SNOW,
                                 &COMET,          &FAIRY_LIGHTS, &AURORA, &FIREWORKS, &CANDY_CANE};
const uint8_t EFFECT_COUNT = 11;

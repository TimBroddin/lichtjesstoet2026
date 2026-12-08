// The show the parent starts from the remote: ten seconds on every wand in range.
//   0 to 1 s   the effect fades to dark
//   1 to 7 s   a white-gold band climbs one wand after the other, 0.6 s each
//   7 to 9 s   every wand at once: gold and white sparkle, the star white
//   9 to 10 s  the effect fades back
#pragma once
#include "frame.h"

constexpr uint32_t SHOW_TURN_MS = 600;

// Changes the effect's picture into the show's, `tMs` after the command came.
// `index` is this wand's place among the `count` wands taking part. The burst
// is at 7 s whatever they are, so a wand that miscounts is still in time.
void renderShow(uint32_t tMs, uint8_t index, uint8_t count, Frame& frame, Star& star);

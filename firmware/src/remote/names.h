// Which wand is whose. Fill in once the wands exist: the address is printed by
// each wand when it starts, and an unnamed wand shows the end of its address
// on the remote's screen. Names are cut to 5 letters.
#pragma once
#include "remote_model.h"

static const WandName WAND_NAMES[] = {
    // {{0xB4, 0x8A, 0x0A, 0x81, 0xA8, 0x64}, "Anna"},
    {{0, 0, 0, 0, 0, 0}, ""},  // placeholder so the table is never empty
};
static const uint8_t WAND_NAME_COUNT = sizeof WAND_NAMES / sizeof WAND_NAMES[0];

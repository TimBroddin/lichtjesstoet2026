#include "settings.h"

#include <Preferences.h>

static const char* SPACE = "wand";

Settings settingsLoad() {
  Preferences p;
  Settings s = {0, false, 0, false, 0, 0};
  if (!p.begin(SPACE, true)) return s;  // nothing saved yet
  s.effect = p.getUChar("effect", 0);
  s.solo = p.getBool("solo", false);
  s.colourIndex = p.getUChar("colour", 0);
  s.colourChosen = p.getBool("chosen", false);
  s.name = (char)p.getUChar("name", 0);
  s.star = p.getUChar("star", 0);
  p.end();
  return s;
}

void settingsSave(const Settings& s) {
  Preferences p;
  if (!p.begin(SPACE, false)) return;
  // Only what changed is written, to spare the flash.
  if (p.getUChar("effect", 255) != s.effect) p.putUChar("effect", s.effect);
  if (p.getBool("solo", !s.solo) != s.solo) p.putBool("solo", s.solo);
  if (p.getUChar("colour", 255) != s.colourIndex) p.putUChar("colour", s.colourIndex);
  if (p.getBool("chosen", !s.colourChosen) != s.colourChosen) p.putBool("chosen", s.colourChosen);
  if (p.getUChar("name", 255) != (uint8_t)s.name) p.putUChar("name", (uint8_t)s.name);
  if (p.getUChar("star", 255) != s.star) p.putUChar("star", s.star);
  p.end();
}

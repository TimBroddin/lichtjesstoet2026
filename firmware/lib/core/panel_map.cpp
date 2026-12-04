#include "panel_map.h"

// The panel is wired in columns of 8: the column is "along", the place in the
// column is "around".
uint16_t ledIndex(uint8_t around, uint8_t along, const PanelLayout& layout) {
  if (layout.reverseAlong) along = ALONG - 1 - along;
  if (layout.reverseAround) around = AROUND - 1 - around;
  if (layout.zigzag && (along & 1)) around = AROUND - 1 - around;
  return (uint16_t)along * AROUND + around;
}

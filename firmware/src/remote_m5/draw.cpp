#include "draw.h"

#include <M5Unified.h>

#include "colour.h"
#include "effects/effect.h"

// The screen is 320 x 240: a top line of 26, a body of 190 and a bottom line
// of 24. The body is a column of slots: three cards, six small cards, six
// rows, or one band. The board has no extra memory, so there is no off-screen
// copy of the whole screen: each slot is drawn in one small off-screen strip
// and put on the screen whole, and only when what it shows has changed.

using Col = uint16_t;  // must stay 16 bits: the library reads a wider number as 24-bit colour
static constexpr Col rgb(uint8_t r, uint8_t g, uint8_t b) { return lgfx::color565(r, g, b); }
static const Col C_BG = rgb(0x0b, 0x0e, 0x14), C_PANEL = rgb(0x15, 0x1a, 0x24), C_TEXT = rgb(0xe8, 0xec, 0xf3);
static const Col C_MUTED = rgb(0x9a, 0xa6, 0xb8), C_GREEN = rgb(0x5f, 0xd3, 0x8a), C_RED = rgb(0xff, 0x5a, 0x4d);
static const Col C_RED_TEXT = rgb(0xff, 0x8a, 0x80), C_YELLOW = rgb(0xff, 0xd3, 0x4d), C_TRACK = rgb(0x2a, 0x32, 0x42);
static const Col C_GREY = rgb(0x3a, 0x42, 0x52), C_THUMB = rgb(0x5a, 0x66, 0x7a);

static const int W = 320, TOP_H = 26, BODY_Y = 26, BODY_H = 190, BOTTOM_Y = 216, BOTTOM_H = 24;
static const int STRIP_H = 63;  // the tallest slot
static const int CARD_H = 63, SMALL_H = 31, ROW_H = 30, LIST_Y = BODY_Y + 5, LIST_ROWS = 6;
static const uint8_t SLOTS = 8;  // 0 top, 1 .. 6 body, 7 bottom

static M5Canvas strip(&M5.Display);
static uint32_t shown[SLOTS];
static bool shownValid[SLOTS];
static uint32_t bodyKind = 0xFFFFFFFF;  // which layout the body has now

// ---- what a slot shows, as one number: it is redrawn when the number changes ----
struct Key {
  uint32_t h = 2166136261u;
  Key& add(uint32_t v) {
    for (int i = 0; i < 4; i++) h = (h ^ ((v >> (8 * i)) & 0xFF)) * 16777619u;
    return *this;
  }
  Key& add(const char* s) {
    for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    h = (h ^ 0xFF) * 16777619u;
    return *this;
  }
};

static bool changed(uint8_t slot, const Key& k) {
  if (shownValid[slot] && shown[slot] == k.h) return false;
  shown[slot] = k.h;
  shownValid[slot] = true;
  return true;
}

static void push(int y, int h) {
  M5.Display.setClipRect(0, y, W, h);
  strip.pushSprite(0, y);
  M5.Display.clearClipRect();
}

static Col paletteCol(uint8_t index) {
  const Rgb c = paletteColour(index);
  return rgb(c.r, c.g, c.b);
}

static void text(const char* s, int x, int y, const lgfx::IFont* font, Col colour, lgfx::textdatum_t datum = middle_left) {
  strip.setFont(font);
  strip.setTextColor(colour);
  strip.setTextDatum(datum);
  strip.drawString(s, x, y);
}

// A small battery: outline, filling, and a nub.
static void cell(int x, int y, int pct, Col colour) {
  strip.drawRect(x, y, 22, 10, colour);
  strip.fillRect(x + 22, y + 3, 2, 4, colour);
  strip.fillRect(x + 2, y + 2, 18 * pct / 100, 6, colour);
}

// ---- the top line ----
static void drawTop(const RemoteView& v, int ownCellPct) {
  char left[REMOTE_LINE], right[8] = "";
  if (v.screen == RemoteScreen::Home) {
    if (v.wandCount == 1) snprintf(left, sizeof left, "1 wand");
    else snprintf(left, sizeof left, "%u wands", (unsigned)v.wandCount);
  } else {
    snprintf(left, sizeof left, "%s", v.title);
  }
  const bool wandCell = v.titlePct >= 0;
  const int pct = wandCell ? v.titlePct : ownCellPct;
  if (pct >= 0) snprintf(right, sizeof right, "%d%%", pct);

  // On the home screen, next to the number of wands: the light setting and the
  // automatic change, when they are not "normal" and "off".
  char status[24] = "";
  if (v.screen == RemoteScreen::Home) {
    const char* light = v.light == LIGHT_DIM ? "dim" : v.light == LIGHT_DARK ? "dark" : "";
    if (v.autoMinutes) snprintf(status, sizeof status, "%s%sauto %u min", light, light[0] ? ", " : "", (unsigned)v.autoMinutes);
    else snprintf(status, sizeof status, "%s", light);
  }

  Key k;
  k.add(1).add(left).add(right).add((uint32_t)v.titleColour).add(wandCell).add(status);
  if (!changed(0, k)) return;
  strip.fillRect(0, 0, W, TOP_H, C_PANEL);
  int x = 10;
  if (v.titleColour >= 0) {
    strip.fillSmoothCircle(16, TOP_H / 2, 6, paletteCol((uint8_t)v.titleColour));
    x = 30;
  }
  text(left, x, TOP_H / 2 + 1, &fonts::DejaVu18, C_TEXT);
  if (status[0]) text(status, x + strip.textWidth(left) + 12, TOP_H / 2 + 2, &fonts::DejaVu12, C_YELLOW);
  if (right[0]) text(right, W - 10, TOP_H / 2 + 1, &fonts::DejaVu12, C_MUTED, middle_right);
  if (!wandCell && pct >= 0) cell(W - 10 - strip.textWidth(right) - 30, TOP_H / 2 - 5, pct, C_MUTED);
  push(0, TOP_H);
}

// ---- the bottom line ----
static void drawBottom(const RemoteView& v) {
  // What the three buttons under the screen do, each over its button.
  const bool home = v.screen == RemoteScreen::Home;
  const char* const a = home ? "together" : "back";
  const char* const b = home ? "show!" : "home";
  const char* const c = home ? "next effect" : v.screen == RemoteScreen::Name ? "save" : "choose";
  Key k;
  k.add(2).add(v.sent).add(a).add(b).add(c);
  if (!changed(SLOTS - 1, k)) return;
  if (v.sent[0]) {
    strip.fillRect(0, 0, W, BOTTOM_H, C_YELLOW);
    text(v.sent, W / 2, BOTTOM_H / 2 + 1, &fonts::DejaVu18, C_BG, middle_center);
  } else {
    strip.fillRect(0, 0, W, BOTTOM_H, C_PANEL);
    text(a, 65, BOTTOM_H / 2 + 1, &fonts::DejaVu12, C_MUTED, middle_center);
    text(b, 160, BOTTOM_H / 2 + 1, &fonts::DejaVu12, C_MUTED, middle_center);
    text(c, 255, BOTTOM_H / 2 + 1, &fonts::DejaVu12, C_MUTED, middle_center);
  }
  push(BOTTOM_Y, BOTTOM_H);
}

// ---- the home screen ----
static Key wandKey(const RemoteWandView& w) {
  Key k;
  k.add(w.who).add(w.effect).add(w.solo).add(w.pct).add(w.colour).add(w.lost).add(w.lost ? w.lostSeconds : 0).add(w.low);
  return k;
}

static void drawCard(uint8_t slot, int y, const RemoteWandView& w) {
  Key k = wandKey(w);
  k.add(10);
  if (!changed(slot, k)) return;
  const int mid = 5 + 29;  // the card is 58 high and starts 5 down
  strip.fillRect(0, 0, W, CARD_H, C_BG);
  strip.fillSmoothRoundRect(8, 5, W - 16, 58, 8, C_PANEL);
  strip.fillSmoothCircle(38, mid, 20, w.lost ? C_GREY : paletteCol(w.colour));
  text(w.who, 38, mid + 1, w.who[1] ? &fonts::DejaVu18 : &fonts::DejaVu24, w.lost ? C_MUTED : C_BG, middle_center);
  char line[40];
  if (w.lost) {
    snprintf(line, sizeof line, "lost %u s", (unsigned)w.lostSeconds);
    text(line, 72, mid - 9, &fonts::DejaVu18, C_RED_TEXT);
    snprintf(line, sizeof line, "was: %s, %s", effectName(w.effect), w.solo ? "solo" : "together");
    text(line, 72, mid + 13, &fonts::DejaVu12, C_MUTED);
  } else {
    text(effectName(w.effect), 72, mid - 9, &fonts::DejaVu18, C_TEXT);
    text(w.solo ? "solo" : "together", 72, mid + 13, &fonts::DejaVu12, C_MUTED);
    snprintf(line, sizeof line, "%u%%", (unsigned)w.pct);
    text(line, W - 20, mid - 9, &fonts::DejaVu12, w.low ? C_RED_TEXT : C_TEXT, middle_right);
    strip.fillSmoothRoundRect(W - 82, mid + 8, 62, 8, 4, C_TRACK);
    const int filled = 62 * w.pct / 100;
    if (filled >= 8) strip.fillSmoothRoundRect(W - 82, mid + 8, filled, 8, 4, w.low ? C_RED : C_GREEN);
    else if (filled > 0) strip.fillRect(W - 80, mid + 9, filled, 6, w.low ? C_RED : C_GREEN);
  }
  push(y, CARD_H);
}

// Four to six wands: half the height, one line each.
static void drawSmallCard(uint8_t slot, int y, const RemoteWandView& w) {
  Key k = wandKey(w);
  k.add(11);
  if (!changed(slot, k)) return;
  const int mid = 15;
  strip.fillRect(0, 0, W, SMALL_H, C_BG);
  strip.fillSmoothRoundRect(8, 1, W - 16, 29, 6, C_PANEL);
  strip.fillSmoothCircle(24, mid, 11, w.lost ? C_GREY : paletteCol(w.colour));
  text(w.who, 24, mid + 1, &fonts::DejaVu12, w.lost ? C_MUTED : C_BG, middle_center);
  char line[24];
  if (w.lost) {
    snprintf(line, sizeof line, "lost %u s", (unsigned)w.lostSeconds);
    text(line, 44, mid + 1, &fonts::DejaVu18, C_RED_TEXT);
  } else {
    text(effectName(w.effect), 44, mid + 1, &fonts::DejaVu18, C_TEXT);
    text(w.solo ? "solo" : "together", 196, mid + 1, &fonts::DejaVu12, C_MUTED);
    snprintf(line, sizeof line, "%u%%", (unsigned)w.pct);
    text(line, W - 18, mid + 1, &fonts::DejaVu12, w.low ? C_RED_TEXT : C_TEXT, middle_right);
  }
  push(y, SMALL_H);
}

// One band in the middle of the body, for a single line of words or the letter.
static void drawBand(uint8_t slot, const char* words, const lgfx::IFont* font, Col colour, bool arrows) {
  Key k;
  k.add(12).add(words).add(arrows);
  if (!changed(slot, k)) return;
  strip.fillRect(0, 0, W, STRIP_H, C_BG);
  text(words, W / 2, STRIP_H / 2 + 2, font, colour, middle_center);
  if (arrows) {
    text("<", 90, STRIP_H / 2 + 2, &fonts::DejaVu24, C_MUTED, middle_center);
    text(">", 230, STRIP_H / 2 + 2, &fonts::DejaVu24, C_MUTED, middle_center);
  }
  push(BODY_Y + (BODY_H - STRIP_H) / 2, STRIP_H);
}

// ---- a list: the menu, the effects, one wand ----
static void drawRow(uint8_t slot, int line, const RemoteView& v, uint8_t first) {
  const uint8_t item = (uint8_t)(first + line);
  const bool there = item < v.rowCount;
  const bool marked = there && item == v.cursor;
  const bool scrolls = v.rowCount > LIST_ROWS;
  Key k;
  k.add(13).add(there).add(marked).add(scrolls ? first : 0).add(scrolls ? v.rowCount : 0);
  if (there) k.add(v.rows[item].name).add(v.rows[item].value).add((uint32_t)v.rows[item].colour).add(v.rows[item].lost);
  if (!changed(slot, k)) return;

  strip.fillRect(0, 0, W, ROW_H, C_BG);
  if (there) {
    const RemoteRowView& r = v.rows[item];
    if (marked) strip.fillSmoothRoundRect(8, 0, 298, ROW_H, 6, C_TEXT);
    text(r.name, 18, ROW_H / 2 + 1, &fonts::DejaVu18, marked ? C_BG : C_TEXT);
    const char* value = r.lost ? "lost" : r.value;
    int x = 296;
    if (value[0]) {
      text(value, x, ROW_H / 2 + 1, &fonts::DejaVu12, r.lost ? (marked ? C_RED : C_RED_TEXT) : marked ? C_GREY : C_MUTED, middle_right);
      x -= strip.textWidth(value) + 12;
    }
    if (r.colour >= 0) strip.fillSmoothCircle(x - 2, ROW_H / 2, 6, paletteCol((uint8_t)r.colour));
  }
  if (scrolls) {
    // The part of the bar on the right that passes this row.
    const int total = LIST_ROWS * ROW_H;
    const int thumbY = total * first / v.rowCount, thumbH = total * LIST_ROWS / v.rowCount;
    const int y0 = line * ROW_H;
    strip.fillRect(313, 0, 3, ROW_H, C_TRACK);
    const int from = thumbY > y0 ? thumbY : y0, to = thumbY + thumbH < y0 + ROW_H ? thumbY + thumbH : y0 + ROW_H;
    if (to > from) strip.fillRect(313, from - y0, 3, to - from, C_THUMB);
  }
  push(LIST_Y + line * ROW_H, ROW_H);
}

// The first row to show so that the marked one is on the screen.
static uint8_t firstShown(uint8_t cursor, uint8_t rows) {
  if (rows <= LIST_ROWS || cursor < 2) return 0;
  const uint8_t last = (uint8_t)(rows - LIST_ROWS);
  return (uint8_t)(cursor - 2) > last ? last : (uint8_t)(cursor - 2);
}

void drawBegin() {
  strip.setColorDepth(16);
  strip.createSprite(W, STRIP_H);
  M5.Display.fillScreen(C_BG);
  for (uint8_t i = 0; i < SLOTS; i++) shownValid[i] = false;
}

void drawScreen(const RemoteView& v, int ownCellPct) {
  // The layout of the body: when it changes, the body is wiped once.
  enum : uint32_t { Empty, Cards, SmallCards, List, Band };
  uint32_t kind = List;
  if (v.screen == RemoteScreen::Home) kind = v.wandCount == 0 ? Band : v.wandCount <= 3 ? Cards + 100 * v.wandCount : SmallCards + 100 * v.wandCount;
  if (v.screen == RemoteScreen::Name || v.wandGone) kind = Band;
  if (kind != bodyKind) {
    bodyKind = kind;
    M5.Display.fillRect(0, BODY_Y, W, BODY_H, C_BG);
    for (uint8_t i = 1; i <= 6; i++) shownValid[i] = false;
  }

  drawTop(v, ownCellPct);
  if (v.screen == RemoteScreen::Home) {
    if (v.wandCount == 0) drawBand(1, "no wand heard yet", &fonts::DejaVu18, C_MUTED, false);
    else if (v.wandCount <= 3)
      for (uint8_t i = 0; i < v.wandCount; i++) drawCard((uint8_t)(1 + i), BODY_Y + i * CARD_H, v.wands[i]);
    else
      for (uint8_t i = 0; i < v.wandCount && i < 6; i++) drawSmallCard((uint8_t)(1 + i), BODY_Y + 2 + i * SMALL_H, v.wands[i]);
  } else if (v.wandGone) {
    drawBand(1, "that wand is gone", &fonts::DejaVu18, C_MUTED, false);
  } else if (v.screen == RemoteScreen::Name) {
    const char letter[2] = {v.letter, 0};
    drawBand(1, letter, &fonts::DejaVu56, C_TEXT, true);
  } else {
    const uint8_t first = firstShown(v.cursor, v.rowCount);
    for (uint8_t line = 0; line < LIST_ROWS; line++) drawRow((uint8_t)(1 + line), line, v, first);
  }
  drawBottom(v);
}

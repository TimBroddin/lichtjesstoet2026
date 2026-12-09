#include "remote_model.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "colour.h"
#include "config.h"
#include "effects/effect.h"

static const uint8_t ALL[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const char* const LIGHT_NAMES[3] = {"normal", "dim", "dark"};
static const uint8_t AUTO_STEPS[4] = {0, 1, 2, 5};

static const uint8_t MENU_FIXED = 5;  // Effect, Everyone together, Light, Show!, Auto change; then the wands
static const uint8_t WAND_ITEMS = 6;  // Effect, Together, Colour, Star, Find it, Name

// Named wands first, by letter; then by address.
static bool comesBefore(const Heartbeat& a, const uint8_t* aMac, const Heartbeat& b, const uint8_t* bMac) {
  if ((a.name != 0) != (b.name != 0)) return a.name != 0;
  if (a.name != b.name) return a.name < b.name;
  return compareAddress(aMac, bMac) < 0;
}

void RemoteModel::onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs) {
  // Until the parent chooses a light or an automatic change on this remote,
  // it follows the wands: a remote that was switched off and on must not undo
  // what was set. "Normal" and "off" say nothing (a wand switched on a moment
  // ago says them too), so only the other values are taken over.
  if (!parentChose_) {
    if (light_ == LIGHT_NORMAL && (hb.light == LIGHT_DIM || hb.light == LIGHT_DARK)) light_ = hb.light;
    if (autoMinutes_ == 0 && validAutoMinutes(hb.autoMinutes)) autoMinutes_ = hb.autoMinutes;
  }
  uint8_t at = count_;
  for (uint8_t i = 0; i < count_; i++)
    if (sameAddress(rows_[i].mac, from)) at = i;
  if (at == count_) {
    if (count_ == REMOTE_MAX_WANDS) return;
    count_++;
    memcpy(rows_[at].mac, from, 6);
  }
  rows_[at].hb = hb;
  rows_[at].lastHeardMs = nowMs;
  // Put it in its place; a new name can move it either way.
  while (at > 0 && comesBefore(rows_[at].hb, rows_[at].mac, rows_[at - 1].hb, rows_[at - 1].mac)) {
    const Row r = rows_[at];
    rows_[at] = rows_[at - 1];
    rows_[at - 1] = r;
    at--;
  }
  while (at + 1 < count_ && comesBefore(rows_[at + 1].hb, rows_[at + 1].mac, rows_[at].hb, rows_[at].mac)) {
    const Row r = rows_[at];
    rows_[at] = rows_[at + 1];
    rows_[at + 1] = r;
    at++;
  }
}

void RemoteModel::onState(const StateMsg& s, uint32_t nowMs) {
  if (s.light > LIGHT_DARK || !validAutoMinutes(s.autoMinutes)) return;
  if (choseHere_ && nowMs - choseHereMs_ < REMOTE_OWN_CHOICE_MS) return;
  light_ = s.light;
  autoMinutes_ = s.autoMinutes;
  parentChose_ = true;  // from now on the wands' heartbeats do not change them
}

const RemoteModel::Row* RemoteModel::chosen() const {
  for (uint8_t i = 0; i < count_; i++)
    if (sameAddress(rows_[i].mac, chosenMac_)) return &rows_[i];
  return nullptr;
}

uint8_t RemoteModel::groupEffect() const {
  for (uint8_t i = 0; i < count_; i++)
    if (!rows_[i].hb.solo) return rows_[i].hb.effect;
  return count_ ? rows_[0].hb.effect : 0;
}

void RemoteModel::who(const Row& r, char* out, size_t n) const {
  if (r.hb.name) snprintf(out, n, "%c", r.hb.name);
  else snprintf(out, n, "%02X", r.mac[5]);
}

void RemoteModel::send(Cmd cmd, uint8_t arg, const uint8_t target[6], uint32_t nowMs) {
  pending_.id = nextId_++;
  memcpy(pending_.target, target, 6);
  pending_.cmd = cmd;
  pending_.arg = arg;
  pendingLeft_ = REPEATS;
  pendingNextMs_ = nowMs;
}

void RemoteModel::say(uint32_t nowMs, const char* format, ...) {
  va_list args;
  va_start(args, format);
  vsnprintf(feedback_, sizeof feedback_, format, args);
  va_end(args);
  feedbackOn_ = true;
  feedbackMs_ = nowMs;
}

void RemoteModel::move(uint8_t& cursor, uint8_t items, bool up) {
  if (items == 0) return;
  cursor = up ? (uint8_t)(cursor == 0 ? items - 1 : cursor - 1) : (uint8_t)(cursor + 1 >= items ? 0 : cursor + 1);
}

void RemoteModel::tick(uint32_t nowMs) {
  if (screen_ != Screen::Home && keySeen_ && nowMs - lastKeyMs_ >= REMOTE_IDLE_MS) screen_ = Screen::Home;
}

bool RemoteModel::lamp(uint32_t nowMs) const {
  if (feedbackOn_ && nowMs - feedbackMs_ < REMOTE_LAMP_SENT_MS) return true;
  const uint32_t phase = nowMs % REMOTE_LAMP_PERIOD_MS;
  if (phase < REMOTE_LAMP_FLASH_MS) return true;
  bool look = count_ == 0;
  for (uint8_t i = 0; i < count_; i++)
    look = look || nowMs - rows_[i].lastHeardMs >= REMOTE_LOST_MS || rows_[i].hb.batteryPct < REMOTE_LOW_PERCENT;
  return look && phase >= REMOTE_LAMP_SECOND_MS && phase < REMOTE_LAMP_SECOND_MS + REMOTE_LAMP_FLASH_MS;
}

void RemoteModel::back() {
  switch (screen_) {
    case Screen::Home: break;
    case Screen::Menu: screen_ = Screen::Home; break;
    case Screen::Effects: screen_ = effectsForWand_ ? Screen::Wand : Screen::Menu; break;
    case Screen::Wand:
      screen_ = Screen::Menu;
      // The wand may have moved in the list (a new name): the marker goes with it.
      for (uint8_t i = 0; i < count_; i++)
        if (sameAddress(rows_[i].mac, chosenMac_)) menuCursor_ = (uint8_t)(MENU_FIXED + i);
      break;
    case Screen::Name: screen_ = Screen::Wand; break;
  }
}

void RemoteModel::key(RemoteKey k, uint32_t nowMs) {
  keySeen_ = true;
  lastKeyMs_ = nowMs;
  if (k == RemoteKey::LongPress) {
    screen_ = Screen::Home;
    return;
  }
  if (k == RemoteKey::Left) {
    back();
    return;
  }
  if (k == RemoteKey::Press) {
    press(nowMs);
    return;
  }
  if (k == RemoteKey::ButtonA || k == RemoteKey::ButtonB || k == RemoteKey::ButtonC) {
    button(k, nowMs);
    return;
  }
  const bool up = k == RemoteKey::Up;
  switch (screen_) {
    case Screen::Home: break;
    case Screen::Menu: move(menuCursor_, (uint8_t)(MENU_FIXED + count_), up); break;
    case Screen::Effects: move(effectCursor_, EFFECT_COUNT, up); break;
    case Screen::Wand: move(wandCursor_, WAND_ITEMS, up); break;
    case Screen::Name: letter_ = up ? (letter_ <= 'A' ? 'Z' : (char)(letter_ - 1)) : (letter_ >= 'Z' ? 'A' : (char)(letter_ + 1)); break;
  }
}

void RemoteModel::button(RemoteKey k, uint32_t nowMs) {
  if (screen_ != Screen::Home) {
    if (k == RemoteKey::ButtonA) back();
    else if (k == RemoteKey::ButtonB) screen_ = Screen::Home;
    else press(nowMs);
    return;
  }
  if (k == RemoteKey::ButtonA) {
    send(Cmd::Together, 0, ALL, nowMs);
    say(nowMs, "everyone together");
  } else if (k == RemoteKey::ButtonB) {
    send(Cmd::Show, 0, ALL, nowMs);
    say(nowMs, "the show!");
  } else {
    const bool justStepped = steppedOnce_ && nowMs - steppedMs_ < REMOTE_NEXT_MS;
    steppedTo_ = (uint8_t)(((justStepped ? steppedTo_ : groupEffect()) + 1) % EFFECT_COUNT);
    steppedOnce_ = true;
    steppedMs_ = nowMs;
    send(Cmd::SetEffect, steppedTo_, ALL, nowMs);
    say(nowMs, "%s: all wands", effectName(steppedTo_));
  }
}

void RemoteModel::press(uint32_t nowMs) {
  char name[4];
  const Row* wand = chosen();
  if (wand) who(*wand, name, sizeof name);
  switch (screen_) {
    case Screen::Home:
      screen_ = Screen::Menu;
      menuCursor_ = 0;
      return;

    case Screen::Menu:
      if (menuCursor_ >= MENU_FIXED + count_) menuCursor_ = 0;  // a row that is not there
      switch (menuCursor_) {
        case 0:
          screen_ = Screen::Effects;
          effectsForWand_ = false;
          effectCursor_ = (uint8_t)(groupEffect() % EFFECT_COUNT);
          return;
        case 1:
          send(Cmd::Together, 0, ALL, nowMs);
          say(nowMs, "everyone together");
          return;
        case 2:
          light_ = (uint8_t)((light_ + 1) % 3);
          parentChose_ = true;
          choseHere_ = true;
          choseHereMs_ = nowMs;
          stateSentOnce_ = false;  // goes out at once
          say(nowMs, "light: %s", LIGHT_NAMES[light_]);
          return;
        case 3:
          send(Cmd::Show, 0, ALL, nowMs);
          say(nowMs, "the show!");
          return;
        case 4: {
          uint8_t step = 0;
          for (uint8_t i = 0; i < 4; i++)
            if (AUTO_STEPS[i] == autoMinutes_) step = i;
          autoMinutes_ = AUTO_STEPS[(step + 1) % 4];
          parentChose_ = true;
          choseHere_ = true;
          choseHereMs_ = nowMs;
          stateSentOnce_ = false;
          if (autoMinutes_) say(nowMs, "new effect every %u min", (unsigned)autoMinutes_);
          else say(nowMs, "auto change off");
          return;
        }
        default:
          memcpy(chosenMac_, rows_[menuCursor_ - MENU_FIXED].mac, 6);
          screen_ = Screen::Wand;
          wandCursor_ = 0;
          return;
      }

    case Screen::Effects:
      if (effectsForWand_ && wand) {
        send(Cmd::SetEffect, effectCursor_, wand->mac, nowMs);
        say(nowMs, "%s: wand %s", effectName(effectCursor_), name);
      } else {
        send(Cmd::SetEffect, effectCursor_, ALL, nowMs);
        say(nowMs, "%s: all wands", effectName(effectCursor_));
      }
      return;

    case Screen::Wand:
      if (!wand) {
        screen_ = Screen::Menu;
        return;
      }
      switch (wandCursor_) {
        case 0:
          screen_ = Screen::Effects;
          effectsForWand_ = true;
          effectCursor_ = (uint8_t)(wand->hb.effect % EFFECT_COUNT);
          return;
        case 1:
          send(Cmd::SetSolo, wand->hb.solo ? 0 : 1, wand->mac, nowMs);
          say(nowMs, "wand %s: %s", name, wand->hb.solo ? "together" : "solo");
          return;
        case 2: {
          const uint8_t next = (uint8_t)((wand->hb.colourIndex + 1) % PALETTE_SIZE);
          send(Cmd::SetColour, next, wand->mac, nowMs);
          say(nowMs, "wand %s: %s", name, paletteName(next));
          return;
        }
        case 3: {
          const uint8_t next = (uint8_t)((wand->hb.star + 1) % STAR_CHOICES);
          send(Cmd::SetStar, next, wand->mac, nowMs);
          if (next == STAR_AS_EFFECT) say(nowMs, "wand %s: star as effect", name);
          else say(nowMs, "wand %s: %s star", name, starChoiceName(next));
          return;
        }
        case 4:
          send(Cmd::Find, 0, wand->mac, nowMs);
          say(nowMs, "wand %s is blinking", name);
          return;
        default:
          screen_ = Screen::Name;
          letter_ = wand->hb.name ? wand->hb.name : 'A';
          return;
      }

    case Screen::Name:
      if (wand) {
        send(Cmd::SetName, (uint8_t)letter_, wand->mac, nowMs);
        say(nowMs, "wand %s is now %c", name, letter_);
      }
      screen_ = Screen::Wand;
      return;
  }
}

bool RemoteModel::nextOutgoing(uint32_t nowMs, Message& out) {
  if (pendingLeft_ && (int32_t)(nowMs - pendingNextMs_) >= 0) {
    out.type = MsgType::Command;
    out.command = pending_;
    pendingLeft_--;
    pendingNextMs_ = nowMs + REPEAT_GAP_MS;
    return true;
  }
  // Normal light and no automatic change that nobody chose are not sent:
  // they could undo what wands out of range still have.
  const bool something = parentChose_ || light_ != LIGHT_NORMAL || autoMinutes_ != 0;
  if (something && !pendingLeft_ && (!stateSentOnce_ || nowMs - stateSentMs_ >= REMOTE_STATE_MS)) {
    stateSentOnce_ = true;
    stateSentMs_ = nowMs;
    out.type = MsgType::State;
    out.state = {light_, autoMinutes_};
    return true;
  }
  return false;
}

static void row(RemoteView& v, const char* name, const char* value = "", int8_t colour = -1, bool lost = false) {
  if (v.rowCount >= REMOTE_VIEW_ROWS) return;
  RemoteRowView& r = v.rows[v.rowCount++];
  snprintf(r.name, sizeof r.name, "%s", name);
  snprintf(r.value, sizeof r.value, "%s", value);
  r.colour = colour;
  r.lost = lost;
}

void RemoteModel::view(uint32_t nowMs, RemoteView& out) const {
  out = RemoteView();
  out.titleColour = -1;
  out.titlePct = -1;
  out.light = light_;
  out.autoMinutes = autoMinutes_;
  out.letter = letter_;
  if (feedbackOn_ && nowMs - feedbackMs_ < REMOTE_FEEDBACK_MS) snprintf(out.sent, sizeof out.sent, "%s", feedback_);
  out.justSent = feedbackOn_ && nowMs - feedbackMs_ < REMOTE_LAMP_SENT_MS;

  out.wandCount = count_;
  for (uint8_t i = 0; i < count_; i++) {
    const Row& r = rows_[i];
    RemoteWandView& w = out.wands[i];
    who(r, w.who, sizeof w.who);
    w.effect = r.hb.effect;
    w.solo = r.hb.solo;
    w.pct = r.hb.batteryPct > 100 ? 100 : r.hb.batteryPct;
    w.colour = (uint8_t)(r.hb.colourIndex % PALETTE_SIZE);
    const uint32_t age = nowMs - r.lastHeardMs;
    w.lost = age >= REMOTE_LOST_MS;
    w.lostSeconds = (uint16_t)(age / 1000 > 999 ? 999 : age / 1000);
    w.low = w.pct < REMOTE_LOW_PERCENT;
  }

  char name[4] = "?";
  char text[REMOTE_TEXT];
  const Row* wand = chosen();
  if (wand) who(*wand, name, sizeof name);
  const int8_t wandColour = wand ? (int8_t)(wand->hb.colourIndex % PALETTE_SIZE) : (int8_t)-1;

  switch (screen_) {
    case Screen::Home:
      out.screen = RemoteScreen::Home;
      return;

    case Screen::Menu:
      out.screen = RemoteScreen::Menu;
      snprintf(out.title, sizeof out.title, "Menu");
      out.cursor = menuCursor_;
      row(out, "Effect", count_ ? effectName(groupEffect()) : "-");
      row(out, "Everyone together");
      row(out, "Light", LIGHT_NAMES[light_ % 3]);
      row(out, "Show!");
      if (autoMinutes_) snprintf(text, sizeof text, "%u min", (unsigned)autoMinutes_);
      else snprintf(text, sizeof text, "off");
      row(out, "Auto change", text);
      for (uint8_t i = 0; i < count_; i++) {
        snprintf(text, sizeof text, "Wand %s", out.wands[i].who);
        row(out, text, "", (int8_t)out.wands[i].colour, out.wands[i].lost);
      }
      return;

    case Screen::Effects:
      out.screen = RemoteScreen::Effects;
      if (effectsForWand_ && wand) {
        snprintf(out.title, sizeof out.title, "Effect: wand %s", name);
        out.titleColour = wandColour;
      } else {
        snprintf(out.title, sizeof out.title, "Effect: all wands");
      }
      out.cursor = effectCursor_;
      for (uint8_t i = 0; i < EFFECT_COUNT; i++) row(out, effectName(i));
      return;

    case Screen::Wand:
      out.screen = RemoteScreen::Wand;
      snprintf(out.title, sizeof out.title, "Wand %s", name);
      if (!wand) {
        out.wandGone = true;
        return;
      }
      out.titleColour = wandColour;
      out.titlePct = wand->hb.batteryPct > 100 ? 100 : wand->hb.batteryPct;
      out.cursor = wandCursor_;
      row(out, "Effect", effectName(wand->hb.effect));
      row(out, "Together", wand->hb.solo ? "no" : "yes");
      row(out, "Colour", paletteName(wand->hb.colourIndex), wandColour);
      row(out, "Star", starChoiceName(wand->hb.star));
      row(out, "Find it");
      if (wand->hb.name) snprintf(text, sizeof text, "%c", wand->hb.name);
      else snprintf(text, sizeof text, "none (%s)", name);
      row(out, "Name", text);
      return;

    case Screen::Name:
      out.screen = RemoteScreen::Name;
      snprintf(out.title, sizeof out.title, "Letter for wand %s", name);
      out.titleColour = wandColour;
      return;
  }
}

// The first of `items` lines to show so that the marked one is on the screen.
static uint8_t firstShown(uint8_t cursor, uint8_t items) {
  if (items <= REMOTE_LINES || cursor < 2) return 0;
  const uint8_t last = (uint8_t)(items - REMOTE_LINES);
  return (uint8_t)(cursor - 2) > last ? last : (uint8_t)(cursor - 2);
}

// The same facts as five lines of text, for the small screen of the backup remote.
void RemoteModel::screen(uint32_t nowMs, char lines[REMOTE_LINES][REMOTE_LINE]) const {
  for (uint8_t i = 0; i < REMOTE_LINES; i++) lines[i][0] = 0;
  const size_t n = REMOTE_LINE;
  RemoteView v;
  view(nowMs, v);

  switch (v.screen) {
    case RemoteScreen::Home:
      if (v.wandCount == 0) snprintf(lines[1], n, "no wand heard yet");
      for (uint8_t i = 0; i < v.wandCount && i < REMOTE_LINES - 1; i++) {
        const RemoteWandView& w = v.wands[i];
        if (w.lost) {
          snprintf(lines[i], n, "%s\tlost %us", w.who, (unsigned)w.lostSeconds);
          continue;
        }
        // A low cell blinks: the number is left out every other half second.
        const bool hidden = w.low && (nowMs / 500) % 2 == 1;
        char percent[6] = "";
        if (!hidden) snprintf(percent, sizeof percent, "%u%%", (unsigned)w.pct);
        snprintf(lines[i], n, "%s\t%s\t%s\t%s", w.who, effectShortName(w.effect), w.solo ? "solo" : "together", percent);
      }
      snprintf(lines[REMOTE_LINES - 1], n, "%s", v.sent[0] ? v.sent : "press: menu");
      return;

    case RemoteScreen::Name:
      snprintf(lines[0], n, "%s:", v.title);
      snprintf(lines[2], n, "          <  %c  >", v.letter);
      snprintf(lines[4], n, "press: save   left: back");
      return;

    case RemoteScreen::Menu:
    case RemoteScreen::Effects:
    case RemoteScreen::Wand: {
      if (v.wandGone) {
        snprintf(lines[1], n, "that wand is gone");
        break;
      }
      const uint8_t first = firstShown(v.cursor, v.rowCount);
      for (uint8_t line = 0; line < REMOTE_LINES && first + line < v.rowCount; line++) {
        const RemoteRowView& r = v.rows[first + line];
        snprintf(lines[line], n, "%s%s%s%s%s", first + line == v.cursor ? "> " : "   ", r.name, r.value[0] ? ": " : "", r.value,
                 r.lost ? " (lost)" : "");
      }
      break;
    }
  }
  // What was just sent covers the bottom line for a moment.
  if (v.sent[0]) snprintf(lines[REMOTE_LINES - 1], n, "%s", v.sent);
}

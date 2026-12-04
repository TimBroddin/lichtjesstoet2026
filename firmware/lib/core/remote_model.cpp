#include "remote_model.h"

#include <cstdio>
#include <cstring>

#include "config.h"
#include "effects/effect.h"

static const uint8_t ALL[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const char* const LIGHT_NAMES[3] = {"normal", "dim", "dark"};

void RemoteModel::onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs) {
  Row* row = nullptr;
  for (uint8_t i = 0; i < count_; i++)
    if (sameAddress(rows_[i].mac, from)) row = &rows_[i];
  if (!row) {
    if (count_ == REMOTE_MAX_WANDS) return;
    // Keep the rows in address order, so they do not jump around.
    uint8_t at = count_;
    while (at > 0 && compareAddress(rows_[at - 1].mac, from) > 0) {
      rows_[at] = rows_[at - 1];
      at--;
    }
    count_++;
    if (marked_ > at) marked_++;
    row = &rows_[at];
    memcpy(row->mac, from, 6);
  }
  row->hb = hb;
  row->lastHeardMs = nowMs;
}

void RemoteModel::send(Cmd cmd, uint8_t arg, const uint8_t target[6], uint32_t nowMs) {
  pending_.id = nextId_++;
  memcpy(pending_.target, target, 6);
  pending_.cmd = cmd;
  pending_.arg = arg;
  pendingLeft_ = REPEATS;
  pendingNextMs_ = nowMs;
}

void RemoteModel::key(RemoteKey k, uint32_t nowMs) {
  switch (k) {
    case RemoteKey::Up:
      marked_ = marked_ == 0 ? count_ : (uint8_t)(marked_ - 1);
      break;
    case RemoteKey::Down:
      marked_ = marked_ >= count_ ? 0 : (uint8_t)(marked_ + 1);
      break;
    case RemoteKey::Press:
      send(Cmd::NextEffect, 0, marked_ == 0 ? ALL : rows_[marked_ - 1].mac, nowMs);
      lastAction_ = marked_ == 0 ? "next effect: all" : "next effect: one";
      break;
    case RemoteKey::Left:
      light_ = (uint8_t)((light_ + 1) % 3);
      send(Cmd::Light, light_, ALL, nowMs);
      lightSentOnce_ = true;
      lightSentMs_ = nowMs;
      lastAction_ = light_ == LIGHT_NORMAL ? "light: normal" : light_ == LIGHT_DIM ? "light: dim" : "light: dark";
      break;
    case RemoteKey::LongPress:
      send(Cmd::Together, 0, ALL, nowMs);
      lastAction_ = "everyone together";
      break;
  }
}

bool RemoteModel::nextOutgoing(uint32_t nowMs, Message& out) {
  out.type = MsgType::Command;
  if (pendingLeft_ && (int32_t)(nowMs - pendingNextMs_) >= 0) {
    out.command = pending_;
    pendingLeft_--;
    pendingNextMs_ = nowMs + REPEAT_GAP_MS;
    return true;
  }
  // The light level is repeated, so a wand that is switched on later follows.
  if (!pendingLeft_ && (!lightSentOnce_ || nowMs - lightSentMs_ >= REMOTE_LIGHT_REPEAT_MS)) {
    lightSentOnce_ = true;
    lightSentMs_ = nowMs;
    out.command.id = nextId_++;
    memcpy(out.command.target, ALL, 6);
    out.command.cmd = Cmd::Light;
    out.command.arg = light_;
    return true;
  }
  return false;
}

void RemoteModel::line(uint8_t i, uint32_t nowMs, char* out, size_t n) const {
  const char mark = i == marked_ ? '>' : ' ';
  if (i == 0) {
    snprintf(out, n, "%cALL  light: %s", mark, LIGHT_NAMES[light_ % 3]);
    return;
  }
  if (i > count_) {
    out[0] = 0;
    return;
  }
  const Row& r = rows_[i - 1];
  char name[6];
  snprintf(name, sizeof name, "%02X%02X", r.mac[4], r.mac[5]);
  for (uint8_t k = 0; k < nameCount_; k++)
    if (sameAddress(names_[k].mac, r.mac)) snprintf(name, sizeof name, "%s", names_[k].name);
  const uint32_t age = (nowMs - r.lastHeardMs) / 1000;
  if (nowMs - r.lastHeardMs >= REMOTE_LOST_MS) {
    snprintf(out, n, "%c%-5s lost %us", mark, name, (unsigned)(age > 999 ? 999 : age));
    return;
  }
  snprintf(out, n, "%c%-5s %-4s %c %3u%% %us", mark, name, effectShortName(r.hb.effect), r.hb.solo ? 'S' : 'T',
           (unsigned)r.hb.batteryPct, (unsigned)age);
}

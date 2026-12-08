#include "sync.h"

#include <cstring>

#include "config.h"

bool RecentIds::isNew(const uint8_t from[6], uint16_t id, uint32_t nowMs) {
  for (const Entry& e : entries_)
    if (e.used && e.id == id && nowMs - e.atMs < 2000 && sameAddress(e.from, from)) return false;
  Entry& e = entries_[next_];
  next_ = (uint8_t)((next_ + 1) % 8);
  e.used = true;
  e.id = id;
  e.atMs = nowMs;
  memcpy(e.from, from, 6);
  return true;
}

Sync::Sync(const uint8_t mac[6], uint8_t effect, bool solo) : effect_(effect), solo_(solo) {
  memcpy(mac_, mac, 6);
  // A solo wand runs 1 to 10 seconds away from the shared clock, by its address.
  soloShift_ = 1000 + ((uint32_t)mac[4] * 256 + mac[5]) % 9000;
}

bool Sync::onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs) {
  if (sameAddress(from, mac_)) return false;

  // Note who is there.
  Peer* slot = nullptr;
  for (Peer& p : peers_)
    if (p.used && sameAddress(p.mac, from)) slot = &p;
  if (!slot)
    for (Peer& p : peers_)
      if (!slot && (!p.used || nowMs - p.lastHeardMs >= PEER_TIMEOUT_MS)) slot = &p;
  if (slot) {
    slot->used = true;
    slot->solo = hb.solo;
    slot->name = hb.name;
    slot->lastHeardMs = nowMs;
    memcpy(slot->mac, from, 6);
  }

  if (hb.solo) return false;  // a solo wand's heartbeat is only for the remote

  // Clocks only move forward, so the group settles on the fastest one. A solo
  // wand keeps following along quietly, so it is in step when it comes back.
  const int32_t ahead = (int32_t)(hb.clockMs - sharedClock(nowMs));
  if (ahead > 0) offset_ += (uint32_t)ahead;

  if (solo_) return false;

  // The change with the highest counter wins; equal counters go to the higher address.
  bool take = hb.change > change_;
  if (hb.change == change_ && hb.effect != effect_) take = rejoining_ || compareAddress(from, mac_) > 0;
  if (hb.change >= change_) rejoining_ = false;
  if (!take) return false;
  change_ = hb.change;
  if (hb.effect == effect_) return false;
  effect_ = hb.effect;
  return true;
}

void Sync::localEffect(uint8_t effect) {
  effect_ = effect;
  if (!solo_) change_++;  // a solo wand's changes are its own business
  sendNow_ = true;
}

void Sync::setSolo(bool solo) {
  if (solo_ && !solo) rejoining_ = true;
  solo_ = solo;
  sendNow_ = true;
}

bool Sync::inGroup(const Peer& p, uint32_t nowMs) const {
  return p.used && !p.solo && nowMs - p.lastHeardMs < PEER_TIMEOUT_MS;
}

uint8_t Sync::wandCount(uint32_t nowMs) const {
  if (solo_) return 1;
  uint8_t n = 1;
  for (const Peer& p : peers_)
    if (inGroup(p, nowMs)) n++;
  return n;
}

uint8_t Sync::wandIndex(uint32_t nowMs) const {
  if (solo_) return 0;
  uint8_t before = 0;
  for (const Peer& p : peers_)
    if (inGroup(p, nowMs) && compareAddress(p.mac, mac_) < 0) before++;
  return before;
}

uint8_t Sync::everyoneCount(uint32_t nowMs) const {
  uint8_t n = 1;
  for (const Peer& p : peers_)
    if (p.used && nowMs - p.lastHeardMs < PEER_TIMEOUT_MS) n++;
  return n;
}

// Named wands first, by letter; then by address.
static bool comesBefore(char aName, const uint8_t* aMac, char bName, const uint8_t* bMac) {
  if ((aName != 0) != (bName != 0)) return aName != 0;
  if (aName != bName) return aName < bName;
  return compareAddress(aMac, bMac) < 0;
}

uint8_t Sync::everyoneIndex(uint32_t nowMs, char ownName) const {
  uint8_t before = 0;
  for (const Peer& p : peers_)
    if (p.used && nowMs - p.lastHeardMs < PEER_TIMEOUT_MS && comesBefore(p.name, p.mac, ownName, mac_)) before++;
  return before;
}

bool Sync::heartbeatDue(uint32_t nowMs) {
  if (!sendNow_ && sentOnce_ && nowMs - lastSentMs_ < HEARTBEAT_MS) return false;
  sendNow_ = false;
  sentOnce_ = true;
  lastSentMs_ = nowMs;
  return true;
}

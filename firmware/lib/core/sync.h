// How wands that are "together" agree on a clock and an effect, with no leader.
#pragma once
#include <cstdint>

#include "protocol.h"

// Remembers which pulses and commands were already acted on, so the repeats
// of a message are acted on once.
class RecentIds {
 public:
  bool isNew(const uint8_t from[6], uint16_t id, uint32_t nowMs);

 private:
  struct Entry {
    bool used = false;
    uint8_t from[6] = {};
    uint16_t id = 0;
    uint32_t atMs = 0;
  };
  Entry entries_[8];
  uint8_t next_ = 0;
};

class Sync {
 public:
  Sync(const uint8_t mac[6], uint8_t effect, bool solo);

  // Takes in another wand's heartbeat. Returns true when this wand's effect
  // changed because of it.
  bool onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs);
  // This wand's own change of effect (button or remote).
  void localEffect(uint8_t effect);
  void setSolo(bool solo);

  uint8_t effect() const { return effect_; }
  bool solo() const { return solo_; }
  uint16_t change() const { return change_; }
  // The clock the group agrees on; it goes into the heartbeat.
  uint32_t sharedClock(uint32_t nowMs) const { return nowMs + offset_; }
  // The clock this wand's effects run on: the shared one, or its own when solo.
  uint32_t effectClock(uint32_t nowMs) const { return sharedClock(nowMs) + (solo_ ? soloShift_ : 0); }
  // The wands that are together and in range, this one included.
  uint8_t wandCount(uint32_t nowMs) const;
  // This wand's place among them, by hardware address.
  uint8_t wandIndex(uint32_t nowMs) const;
  // For the show, which every wand in range joins, solo ones too: how many
  // there are, and this wand's place among them. The order is by the letter
  // the parent gave (wands without one come last), then by hardware address.
  uint8_t everyoneCount(uint32_t nowMs) const;
  uint8_t everyoneIndex(uint32_t nowMs, char ownName) const;
  // True when it is time to send a heartbeat (and notes that one is sent).
  bool heartbeatDue(uint32_t nowMs);
  // Something the remote shows has changed: the next heartbeat goes at once.
  void tellNow() { sendNow_ = true; }

 private:
  struct Peer {
    bool used = false;
    bool solo = false;
    char name = 0;
    uint8_t mac[6] = {};
    uint32_t lastHeardMs = 0;
  };
  bool inGroup(const Peer& p, uint32_t nowMs) const;

  uint8_t mac_[6];
  uint8_t effect_;
  bool solo_;
  bool rejoining_ = false;  // just came back from solo: take the group's effect
  uint16_t change_ = 0;
  uint32_t offset_ = 0;
  uint32_t soloShift_;
  bool sendNow_ = true;
  bool sentOnce_ = false;
  uint32_t lastSentMs_ = 0;
  Peer peers_[8];
};

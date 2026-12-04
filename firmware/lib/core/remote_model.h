// The parent's remote: what it knows about the wands, what its four inputs
// do, and what it broadcasts. No screen or radio in here.
#pragma once
#include <cstddef>
#include <cstdint>

#include "protocol.h"

constexpr uint8_t REMOTE_MAX_WANDS = 4;
constexpr uint32_t REMOTE_LOST_MS = 10000;  // a wand not heard this long is "lost"
constexpr uint32_t REMOTE_LIGHT_REPEAT_MS = 1000;
constexpr size_t REMOTE_LINE = 24;          // room for one line of the screen

// Up and Down move the marker, Press goes to the next effect for the marked
// row, Left steps the light for all wands, a long press puts everyone together.
enum class RemoteKey { Up, Down, Left, Press, LongPress };

struct WandName {
  uint8_t mac[6];
  const char* name;
};

class RemoteModel {
 public:
  RemoteModel(const WandName* names, uint8_t nameCount) : names_(names), nameCount_(nameCount) {}

  void onHeartbeat(const uint8_t from[6], const Heartbeat& hb, uint32_t nowMs);
  void key(RemoteKey k, uint32_t nowMs);
  // The next message to broadcast now, if there is one.
  bool nextOutgoing(uint32_t nowMs, Message& out);

  uint8_t wandCount() const { return count_; }
  uint8_t marked() const { return marked_; }  // 0 = all wands, 1.. = one wand
  uint8_t light() const { return light_; }
  // Line 0 is the "all" row, lines 1.. are the wands.
  void line(uint8_t i, uint32_t nowMs, char* out, size_t n) const;
  // What the last key did, for the bottom of the screen.
  const char* lastAction() const { return lastAction_; }

 private:
  struct Row {
    uint8_t mac[6];
    Heartbeat hb;
    uint32_t lastHeardMs;
  };
  void send(Cmd cmd, uint8_t arg, const uint8_t target[6], uint32_t nowMs);

  const WandName* names_;
  uint8_t nameCount_;
  Row rows_[REMOTE_MAX_WANDS];
  uint8_t count_ = 0;
  uint8_t marked_ = 0;
  uint8_t light_ = LIGHT_NORMAL;
  const char* lastAction_ = "";
  uint16_t nextId_ = 1;
  Command pending_ = {};
  uint8_t pendingLeft_ = 0;
  uint32_t pendingNextMs_ = 0;
  bool lightSentOnce_ = false;
  uint32_t lightSentMs_ = 0;
};

// The messages wands and the remote broadcast to each other.
#pragma once
#include <cstddef>
#include <cstdint>

#include "colour.h"

constexpr uint8_t PROTOCOL_VERSION = 1;
constexpr size_t MESSAGE_MAX = 16;  // the longest encoded message, in bytes

enum class MsgType : uint8_t { Heartbeat = 1, Pulse = 2, Command = 3 };

// Sent about twice a second by every wand, and at once when its effect changes.
struct Heartbeat {
  bool solo;
  uint32_t clockMs;
  uint8_t effect;
  uint16_t change;       // goes up with every effect change; the highest wins
  uint8_t batteryPct;
  uint8_t colourIndex;
  uint8_t light;         // LIGHT_NORMAL, LIGHT_DIM or LIGHT_DARK, as told by the remote
};

// A flick. Sent REPEATS times with the same id.
struct PulseMsg {
  uint16_t id;
  Rgb colour;
};

enum class Cmd : uint8_t { NextEffect = 1, Light = 2, Together = 3 };
constexpr uint8_t LIGHT_NORMAL = 0, LIGHT_DIM = 1, LIGHT_DARK = 2;

// From the remote. Sent REPEATS times with the same id.
struct Command {
  uint16_t id;
  uint8_t target[6];  // a wand's address, or FF:FF:FF:FF:FF:FF for all
  Cmd cmd;
  uint8_t arg;        // for Light: the level
};

struct Message {
  MsgType type;
  Heartbeat heartbeat;
  PulseMsg pulse;
  Command command;
};

// Returns the number of bytes written (at most MESSAGE_MAX).
size_t encodeMessage(const Message& m, uint8_t* out);
// False for anything that is not one of our messages in this version.
bool decodeMessage(const uint8_t* data, size_t len, Message& out);

bool isForAll(const uint8_t target[6]);
bool sameAddress(const uint8_t a[6], const uint8_t b[6]);
// Negative, zero or positive, like memcmp.
int compareAddress(const uint8_t a[6], const uint8_t b[6]);

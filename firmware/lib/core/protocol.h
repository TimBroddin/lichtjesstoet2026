// The messages wands and the remote broadcast to each other.
#pragma once
#include <cstddef>
#include <cstdint>

#include "colour.h"

// Version 2 since 9 December 2026 (names, automatic change, the State message,
// new commands). A device ignores every message of another version, so wands
// and remote are always flashed together.
constexpr uint8_t PROTOCOL_VERSION = 2;
constexpr size_t MESSAGE_MAX = 20;  // the longest encoded message, in bytes

enum class MsgType : uint8_t { Heartbeat = 1, Pulse = 2, Command = 3, State = 4 };

// Sent about twice a second by every wand, and at once when its effect changes.
struct Heartbeat {
  bool solo;
  uint32_t clockMs;
  uint8_t effect;
  uint16_t change;       // goes up with every effect change; the highest wins
  uint8_t batteryPct;
  uint8_t colourIndex;
  uint8_t light;         // LIGHT_NORMAL, LIGHT_DIM or LIGHT_DARK, as told by the remote
  char name;             // the letter the parent gave this wand, 'A'..'Z', or 0 for none
  uint8_t autoMinutes;   // automatic change of effect, as told by the remote; 0 is off
};

// A raise of the wand. Sent REPEATS times with the same id.
struct PulseMsg {
  uint16_t id;
  Rgb colour;
};

constexpr uint8_t LIGHT_NORMAL = 0, LIGHT_DIM = 1, LIGHT_DARK = 2;
// Automatic change can be off (0) or every 1, 2 or 5 minutes.
bool validAutoMinutes(uint8_t minutes);

// From the remote, once a second: what holds for every wand as long as the
// remote is there. A wand that hears none for a minute goes back to normal light.
struct StateMsg {
  uint8_t light;
  uint8_t autoMinutes;
};

enum class Cmd : uint8_t {
  SetEffect = 1,  // arg: the effect. To one wand, it also makes that wand solo.
  Together = 2,   // a solo wand rejoins
  SetSolo = 3,    // arg: 1 solo, 0 together
  SetColour = 4,  // arg: the palette colour
  SetName = 5,    // arg: 'A'..'Z'
  Find = 6,       // blink white for three seconds
  Show = 7,       // the ten-second show
};

// From the remote. Sent REPEATS times with the same id.
struct Command {
  uint16_t id;
  uint8_t target[6];  // a wand's address, or FF:FF:FF:FF:FF:FF for all
  Cmd cmd;
  uint8_t arg;
};

struct Message {
  MsgType type;
  Heartbeat heartbeat;
  PulseMsg pulse;
  Command command;
  StateMsg state;
};

// Returns the number of bytes written (at most MESSAGE_MAX).
size_t encodeMessage(const Message& m, uint8_t* out);
// False for anything that is not one of our messages in this version.
bool decodeMessage(const uint8_t* data, size_t len, Message& out);

bool isForAll(const uint8_t target[6]);
bool sameAddress(const uint8_t a[6], const uint8_t b[6]);
// Negative, zero or positive, like memcmp.
int compareAddress(const uint8_t a[6], const uint8_t b[6]);

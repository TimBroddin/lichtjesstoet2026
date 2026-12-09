#include "protocol.h"

#include <cstring>

// Every message starts with "LW", the version and the type.
static const size_t HEADER = 4;
static const size_t HEARTBEAT_LEN = HEADER + 14, PULSE_LEN = HEADER + 5, COMMAND_LEN = HEADER + 10, STATE_LEN = HEADER + 2;

bool validAutoMinutes(uint8_t m) { return m == 0 || m == 1 || m == 2 || m == 5; }

size_t encodeMessage(const Message& m, uint8_t* out) {
  out[0] = 'L';
  out[1] = 'W';
  out[2] = PROTOCOL_VERSION;
  out[3] = (uint8_t)m.type;
  uint8_t* p = out + HEADER;
  switch (m.type) {
    case MsgType::Heartbeat: {
      const Heartbeat& h = m.heartbeat;
      p[0] = h.solo ? 1 : 0;
      p[1] = (uint8_t)h.clockMs;
      p[2] = (uint8_t)(h.clockMs >> 8);
      p[3] = (uint8_t)(h.clockMs >> 16);
      p[4] = (uint8_t)(h.clockMs >> 24);
      p[5] = h.effect;
      p[6] = (uint8_t)h.change;
      p[7] = (uint8_t)(h.change >> 8);
      p[8] = h.batteryPct;
      p[9] = h.colourIndex;
      p[10] = h.light;
      p[11] = (uint8_t)h.name;
      p[12] = h.autoMinutes;
      p[13] = h.star;
      return HEARTBEAT_LEN;
    }
    case MsgType::Pulse:
      p[0] = (uint8_t)m.pulse.id;
      p[1] = (uint8_t)(m.pulse.id >> 8);
      p[2] = m.pulse.colour.r;
      p[3] = m.pulse.colour.g;
      p[4] = m.pulse.colour.b;
      return PULSE_LEN;
    case MsgType::Command:
      p[0] = (uint8_t)m.command.id;
      p[1] = (uint8_t)(m.command.id >> 8);
      memcpy(p + 2, m.command.target, 6);
      p[8] = (uint8_t)m.command.cmd;
      p[9] = m.command.arg;
      return COMMAND_LEN;
    case MsgType::State:
      p[0] = m.state.light;
      p[1] = m.state.autoMinutes;
      return STATE_LEN;
  }
  return 0;
}

bool decodeMessage(const uint8_t* data, size_t len, Message& out) {
  if (len < HEADER || data[0] != 'L' || data[1] != 'W' || data[2] != PROTOCOL_VERSION) return false;
  const uint8_t* p = data + HEADER;
  switch (data[3]) {
    case (uint8_t)MsgType::Heartbeat: {
      if (len != HEARTBEAT_LEN) return false;
      Heartbeat& h = out.heartbeat;
      h.solo = p[0] != 0;
      h.clockMs = (uint32_t)p[1] | (uint32_t)p[2] << 8 | (uint32_t)p[3] << 16 | (uint32_t)p[4] << 24;
      h.effect = p[5];
      h.change = (uint16_t)(p[6] | p[7] << 8);
      h.batteryPct = p[8];
      h.colourIndex = p[9];
      h.light = p[10];
      h.name = p[11] >= 'A' && p[11] <= 'Z' ? (char)p[11] : 0;
      h.autoMinutes = validAutoMinutes(p[12]) ? p[12] : 0;
      h.star = p[13] < STAR_CHOICES ? p[13] : STAR_AS_EFFECT;
      out.type = MsgType::Heartbeat;
      return true;
    }
    case (uint8_t)MsgType::Pulse:
      if (len != PULSE_LEN) return false;
      out.pulse.id = (uint16_t)(p[0] | p[1] << 8);
      out.pulse.colour = {p[2], p[3], p[4]};
      out.type = MsgType::Pulse;
      return true;
    case (uint8_t)MsgType::Command:
      if (len != COMMAND_LEN) return false;
      if (p[8] < 1 || p[8] > 8) return false;
      out.command.id = (uint16_t)(p[0] | p[1] << 8);
      memcpy(out.command.target, p + 2, 6);
      out.command.cmd = (Cmd)p[8];
      out.command.arg = p[9];
      out.type = MsgType::Command;
      return true;
    case (uint8_t)MsgType::State:
      if (len != STATE_LEN) return false;
      if (p[0] > LIGHT_DARK || !validAutoMinutes(p[1])) return false;
      out.state = {p[0], p[1]};
      out.type = MsgType::State;
      return true;
  }
  return false;
}

bool isForAll(const uint8_t target[6]) {
  for (int i = 0; i < 6; i++)
    if (target[i] != 0xFF) return false;
  return true;
}

bool sameAddress(const uint8_t a[6], const uint8_t b[6]) { return memcmp(a, b, 6) == 0; }
int compareAddress(const uint8_t a[6], const uint8_t b[6]) { return memcmp(a, b, 6); }

#include <unity.h>

#include <cstring>
#include <initializer_list>

#include "protocol.h"

void setUp() {}
void tearDown() {}

static uint8_t buf[MESSAGE_MAX];

void test_heartbeat_round_trip() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {true, 0x12345678, 3, 0xABCD, 87, 5, LIGHT_DIM, 'K', 2, STAR_WHITE};
  const size_t n = encodeMessage(m, buf);
  TEST_ASSERT_TRUE(n <= MESSAGE_MAX);
  Message d = {};
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  TEST_ASSERT_TRUE(d.type == MsgType::Heartbeat);
  TEST_ASSERT_TRUE(d.heartbeat.solo);
  TEST_ASSERT_EQUAL_UINT32(0x12345678, d.heartbeat.clockMs);
  TEST_ASSERT_EQUAL_UINT8(3, d.heartbeat.effect);
  TEST_ASSERT_EQUAL_UINT16(0xABCD, d.heartbeat.change);
  TEST_ASSERT_EQUAL_UINT8(87, d.heartbeat.batteryPct);
  TEST_ASSERT_EQUAL_UINT8(5, d.heartbeat.colourIndex);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DIM, d.heartbeat.light);
  TEST_ASSERT_EQUAL_CHAR('K', d.heartbeat.name);
  TEST_ASSERT_EQUAL_UINT8(2, d.heartbeat.autoMinutes);
  TEST_ASSERT_EQUAL_UINT8(STAR_WHITE, d.heartbeat.star);
}

void test_a_heartbeat_star_that_is_no_choice_is_as_the_effect() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {false, 1, 0, 0, 100, 0, 0, 0, 0, STAR_CHOICES};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  TEST_ASSERT_EQUAL_UINT8(STAR_AS_EFFECT, d.heartbeat.star);
}

void test_a_heartbeat_name_that_is_not_a_letter_is_no_name() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  for (char bad : {'a', '1', ' ', (char)200}) {
    m.heartbeat = {false, 1, 0, 0, 100, 0, 0, bad, 0};
    const size_t n = encodeMessage(m, buf);
    Message d = {};
    TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
    TEST_ASSERT_EQUAL_CHAR(0, d.heartbeat.name);
  }
}

void test_pulse_round_trip() {
  Message m = {};
  m.type = MsgType::Pulse;
  m.pulse = {0xBEEF, {1, 2, 3}};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  TEST_ASSERT_TRUE(d.type == MsgType::Pulse);
  TEST_ASSERT_EQUAL_UINT16(0xBEEF, d.pulse.id);
  TEST_ASSERT_TRUE(d.pulse.colour == (Rgb{1, 2, 3}));
}

void test_command_round_trip() {
  for (Cmd cmd : {Cmd::SetEffect, Cmd::Together, Cmd::SetSolo, Cmd::SetColour, Cmd::SetName, Cmd::Find, Cmd::Show, Cmd::SetStar}) {
    Message m = {};
    m.type = MsgType::Command;
    m.command = {77, {1, 2, 3, 4, 5, 6}, cmd, 9};
    const size_t n = encodeMessage(m, buf);
    Message d = {};
    TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
    TEST_ASSERT_TRUE(d.type == MsgType::Command);
    TEST_ASSERT_EQUAL_UINT16(77, d.command.id);
    const uint8_t target[6] = {1, 2, 3, 4, 5, 6};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(target, d.command.target, 6);
    TEST_ASSERT_TRUE(d.command.cmd == cmd);
    TEST_ASSERT_EQUAL_UINT8(9, d.command.arg);
  }
}

void test_state_round_trip() {
  Message m = {};
  m.type = MsgType::State;
  m.state = {LIGHT_DARK, 5};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  TEST_ASSERT_TRUE(d.type == MsgType::State);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DARK, d.state.light);
  TEST_ASSERT_EQUAL_UINT8(5, d.state.autoMinutes);
}

void test_a_state_that_makes_no_sense_is_ignored() {
  Message m = {};
  m.type = MsgType::State;
  Message d = {};
  m.state = {3, 0};
  TEST_ASSERT_FALSE(decodeMessage(buf, encodeMessage(m, buf), d));
  m.state = {LIGHT_DIM, 4};
  TEST_ASSERT_FALSE(decodeMessage(buf, encodeMessage(m, buf), d));
  for (uint8_t ok : {0, 1, 2, 5}) {
    m.state = {LIGHT_DIM, ok};
    TEST_ASSERT_TRUE(decodeMessage(buf, encodeMessage(m, buf), d));
  }
}

void test_stray_traffic_is_ignored() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {false, 1, 0, 0, 100, 0, 0, 0, 0};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  uint8_t copy[MESSAGE_MAX + 4];
  memcpy(copy, buf, n);
  TEST_ASSERT_FALSE(decodeMessage(copy, 0, d));
  TEST_ASSERT_FALSE(decodeMessage(copy, 3, d));
  TEST_ASSERT_FALSE(decodeMessage(copy, n - 1, d));  // cut short
  TEST_ASSERT_FALSE(decodeMessage(copy, n + 1, d));  // too long
  copy[0] = 'X';
  TEST_ASSERT_FALSE(decodeMessage(copy, n, d));      // not ours
  copy[0] = 'L';
  copy[2] = PROTOCOL_VERSION + 1;
  TEST_ASSERT_FALSE(decodeMessage(copy, n, d));      // a later version
  copy[2] = PROTOCOL_VERSION;
  copy[3] = 9;
  TEST_ASSERT_FALSE(decodeMessage(copy, n, d));      // unknown type
  // the radio test's message
  const uint8_t spike[17] = {0x4C, 0x53, 0x52, 0x54, 1};
  TEST_ASSERT_FALSE(decodeMessage(spike, sizeof spike, d));
}

// A wand or remote still on an earlier firmware.
void test_the_old_version_is_ignored() {
  TEST_ASSERT_EQUAL_UINT8(3, PROTOCOL_VERSION);
  const uint8_t oldHeartbeat[15] = {'L', 'W', 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 100, 0, 0};
  const uint8_t oldCommand[14] = {'L', 'W', 1, 3, 1, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 1, 0};
  Message d = {};
  TEST_ASSERT_FALSE(decodeMessage(oldHeartbeat, sizeof oldHeartbeat, d));
  TEST_ASSERT_FALSE(decodeMessage(oldCommand, sizeof oldCommand, d));
  // Not by its length alone: a message of today with yesterday's number is refused too.
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {false, 1000, 3, 1, 80, 0, 0, 'A', 0};
  const size_t n = encodeMessage(m, buf);
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  for (uint8_t old : {1, 2}) {
    buf[2] = old;
    TEST_ASSERT_FALSE(decodeMessage(buf, n, d));
  }
}

void test_a_command_with_an_unknown_number_is_ignored() {
  Message m = {};
  m.type = MsgType::Command;
  m.command = {1, {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, Cmd::Find, 0};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  for (uint8_t bad : {0, 9, 200}) {
    buf[12] = bad;
    TEST_ASSERT_FALSE(decodeMessage(buf, n, d));
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_heartbeat_round_trip);
  RUN_TEST(test_a_heartbeat_name_that_is_not_a_letter_is_no_name);
  RUN_TEST(test_a_heartbeat_star_that_is_no_choice_is_as_the_effect);
  RUN_TEST(test_pulse_round_trip);
  RUN_TEST(test_command_round_trip);
  RUN_TEST(test_state_round_trip);
  RUN_TEST(test_a_state_that_makes_no_sense_is_ignored);
  RUN_TEST(test_stray_traffic_is_ignored);
  RUN_TEST(test_the_old_version_is_ignored);
  RUN_TEST(test_a_command_with_an_unknown_number_is_ignored);
  return UNITY_END();
}

#include <unity.h>

#include <cstring>

#include "protocol.h"

void setUp() {}
void tearDown() {}

static uint8_t buf[MESSAGE_MAX];

void test_heartbeat_round_trip() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {true, 0x12345678, 3, 0xABCD, 87, 5, LIGHT_DIM};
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
  Message m = {};
  m.type = MsgType::Command;
  m.command = {77, {1, 2, 3, 4, 5, 6}, Cmd::Light, LIGHT_DARK};
  const size_t n = encodeMessage(m, buf);
  Message d = {};
  TEST_ASSERT_TRUE(decodeMessage(buf, n, d));
  TEST_ASSERT_TRUE(d.type == MsgType::Command);
  TEST_ASSERT_EQUAL_UINT16(77, d.command.id);
  const uint8_t target[6] = {1, 2, 3, 4, 5, 6};
  TEST_ASSERT_EQUAL_UINT8_ARRAY(target, d.command.target, 6);
  TEST_ASSERT_TRUE(d.command.cmd == Cmd::Light);
  TEST_ASSERT_EQUAL_UINT8(LIGHT_DARK, d.command.arg);
}

void test_stray_traffic_is_ignored() {
  Message m = {};
  m.type = MsgType::Heartbeat;
  m.heartbeat = {false, 1, 0, 0, 100, 0, 0};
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

void test_a_command_with_an_unknown_number_is_ignored() {
  Message m = {};
  m.type = MsgType::Command;
  m.command = {1, {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, Cmd::NextEffect, 0};
  const size_t n = encodeMessage(m, buf);
  buf[12] = 9;
  Message d = {};
  TEST_ASSERT_FALSE(decodeMessage(buf, n, d));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_heartbeat_round_trip);
  RUN_TEST(test_pulse_round_trip);
  RUN_TEST(test_command_round_trip);
  RUN_TEST(test_stray_traffic_is_ignored);
  RUN_TEST(test_a_command_with_an_unknown_number_is_ignored);
  return UNITY_END();
}

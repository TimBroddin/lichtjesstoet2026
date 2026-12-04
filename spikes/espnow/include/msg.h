// The one message of the radio test. Both boards broadcast it once a second.
#pragma once
#include <stdint.h>

#ifndef RADIO_CHANNEL
#define RADIO_CHANNEL 1
#endif

static const uint32_t TEST_MAGIC = 0x5452534C; // "LSRT"
static const uint8_t FROM_WAND = 1; // the ESP32
static const uint8_t FROM_REMOTE = 2; // the ESP8266

struct __attribute__((packed)) TestMsg {
  uint32_t magic;
  uint8_t from;
  uint32_t seq; // the sender's own counter, starting at 1
  uint32_t heard; // how many messages the sender has received from the other kind
  uint32_t lastSeq; // the seq of the last one it received
};

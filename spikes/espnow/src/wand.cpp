// Radio test, wand side: a classic ESP32 (the T-Energy).
// Broadcasts a message every second, counts the remote's messages, and
// reports once a second on the serial port. The on-board blue LED (GPIO 5 on
// the T-Energy) changes state each time the remote is heard.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "msg.h"

static const int LED_PIN = 5;
static const uint8_t everyone[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static volatile uint32_t heard = 0;
static volatile uint32_t lastSeq = 0;
static volatile uint32_t remoteHeard = 0;
static volatile int lastRssi = 0;
static volatile bool led = false;
static uint8_t lastFrom[6];
static uint32_t sent = 0;
static uint32_t sendErrors = 0;

static void handle(const uint8_t *mac, const uint8_t *data, int len, int rssi) {
  TestMsg m;
  if (len != (int)sizeof m) return;
  memcpy(&m, data, sizeof m);
  if (m.magic != TEST_MAGIC || m.from != FROM_REMOTE) return;
  heard = heard + 1;
  lastSeq = m.seq;
  remoteHeard = m.heard;
  lastRssi = rssi;
  memcpy(lastFrom, mac, 6);
  led = !led;
  digitalWrite(LED_PIN, led);
}

// The receive callback changed shape between Arduino core 2 and core 3.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  handle(info->src_addr, data, len, info->rx_ctrl ? info->rx_ctrl->rssi : 0);
}
#else
static void onReceive(const uint8_t *mac, const uint8_t *data, int len) { handle(mac, data, len, 0); }
#endif

static void halt(const char *why) {
  for (;;) {
    Serial.printf("STOPPED: %s\n", why);
    delay(2000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect();
  esp_err_t chErr = esp_wifi_set_channel(RADIO_CHANNEL, WIFI_SECOND_CHAN_NONE);
  uint8_t ch = 0;
  wifi_second_chan_t second;
  esp_wifi_get_channel(&ch, &second);

  if (esp_now_init() != ESP_OK) halt("esp_now_init failed");
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, everyone, 6);
  peer.channel = 0; // whatever channel the radio is on
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) halt("esp_now_add_peer failed");

  uint32_t version = 0;
  esp_now_get_version(&version);
  Serial.printf("\nRadio test, wand side (ESP32)\n");
  Serial.printf("address %s, channel %u (asked for %d, set_channel returned %d)\n", WiFi.macAddress().c_str(), ch,
                RADIO_CHANNEL, (int)chErr);
  Serial.printf("Arduino core %d.%d.%d, ESP-NOW version %u\n", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR,
                ESP_ARDUINO_VERSION_PATCH, (unsigned)version);
}

void loop() {
  static uint32_t nextSend = 0;
  if ((int32_t)(millis() - nextSend) < 0) return;
  nextSend = millis() + 1000;

  TestMsg m;
  m.magic = TEST_MAGIC;
  m.from = FROM_WAND;
  m.seq = ++sent;
  m.heard = heard;
  m.lastSeq = lastSeq;
  if (esp_now_send(everyone, (const uint8_t *)&m, sizeof m) != ESP_OK) sendErrors++;

  if (heard == 0) {
    Serial.printf("sent %u | nothing heard from the remote yet", (unsigned)sent);
  } else {
    Serial.printf("sent %u | heard %u, last #%u at %d dBm from %02X:%02X:%02X:%02X:%02X:%02X | remote got %u of mine",
                  (unsigned)sent, (unsigned)heard, (unsigned)lastSeq, lastRssi, lastFrom[0], lastFrom[1], lastFrom[2],
                  lastFrom[3], lastFrom[4], lastFrom[5], (unsigned)remoteHeard);
  }
  if (sendErrors) Serial.printf(" | %u send errors", (unsigned)sendErrors);
  Serial.println();
}

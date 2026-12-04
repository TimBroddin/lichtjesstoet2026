#include "radio.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"

static const uint8_t EVERYONE[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Filled by the Wi-Fi task, emptied by the main loop.
static Received inbox[8];
static volatile uint8_t inboxCount = 0;
static portMUX_TYPE inboxLock = portMUX_INITIALIZER_UNLOCKED;
static bool ready = false;

static void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  Received r;
  if (len <= 0 || !decodeMessage(data, (size_t)len, r.msg)) return;
  memcpy(r.from, info->src_addr, 6);
  portENTER_CRITICAL(&inboxLock);
  if (inboxCount < 8) {
    inbox[inboxCount] = r;
    inboxCount = inboxCount + 1;
  }
  portEXIT_CRITICAL(&inboxLock);
}

bool radioBegin() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect();
  esp_wifi_set_channel(RADIO_CHANNEL, WIFI_SECOND_CHAN_NONE);
  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, EVERYONE, 6);
  peer.channel = 0;  // whatever channel the radio is on
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  ready = esp_now_add_peer(&peer) == ESP_OK;
  return ready;
}

void radioSend(const Message& m) {
  if (!ready) return;
  uint8_t bytes[MESSAGE_MAX];
  const size_t n = encodeMessage(m, bytes);
  if (n) esp_now_send(EVERYONE, bytes, n);
}

uint8_t radioTake(Received* out, uint8_t max) {
  portENTER_CRITICAL(&inboxLock);
  const uint8_t n = inboxCount < max ? inboxCount : max;
  for (uint8_t i = 0; i < n; i++) out[i] = inbox[i];
  inboxCount = 0;
  portEXIT_CRITICAL(&inboxLock);
  return n;
}

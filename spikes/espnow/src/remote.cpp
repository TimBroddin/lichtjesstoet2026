// Radio test, remote side: the WeMos ESP8266 board with OLED and joystick.
// Broadcasts a message every second, counts the wand's messages, and shows
// the counts on the OLED and the serial port.
//
// It also settles two things about the board itself:
//  - which of GPIO 4 and 5 is the OLED's data line (it tries both orders);
//  - which GPIOs the joystick is on (it watches every candidate pin and
//    shows the last one that changed).

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <espnow.h>
#include <Wire.h>
#include <SSD1306Wire.h>
#include "msg.h"

static uint8_t everyone[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static volatile uint32_t heard = 0;
static volatile uint32_t lastSeq = 0;
static volatile uint32_t wandHeard = 0;
static volatile uint32_t lastHeardAt = 0;
static uint8_t lastFrom[6];
static uint32_t sent = 0;
static uint32_t sendErrors = 0;

// Joystick candidates: every GPIO that is not the OLED (4, 5), the serial
// port (1, 3) or the flash chip (6-11). One joystick direction is said to be
// wired to reset; that one restarts the board instead of showing up here.
// Found on 4 December: up 12, down 13, left 0, press 14. "Right" is on
// nothing: not on these pins, not on GPIO 3 (the serial input) or the
// analogue pin, which were added to look for it, and it is not reset.
static const uint8_t pins[] = {0, 2, 3, 12, 13, 14, 15, 16};
static const int pinCount = sizeof pins;
static bool pinState[pinCount];
static int changedPin = -1;
static bool changedTo = false;
static int analogRest = 0; // the analogue pin's reading at start
static int analogNow = 0;
static bool analogMoved = false;

static SSD1306Wire *display = nullptr;
static int oledSda = -1, oledScl = -1;
static uint8_t oledAddr = 0;

#ifdef REMOTE_AP_STA
static const char *modeName = "AP+STA";
#else
static const char *modeName = "STA";
#endif

static void onReceive(uint8_t *mac, uint8_t *data, uint8_t len) {
  TestMsg m;
  if (len != sizeof m) return;
  memcpy(&m, data, sizeof m);
  if (m.magic != TEST_MAGIC || m.from != FROM_WAND) return;
  heard = heard + 1;
  lastSeq = m.seq;
  wandHeard = m.heard;
  lastHeardAt = millis();
  memcpy(lastFrom, mac, 6);
}

static bool answers(int sda, int scl, uint8_t addr) {
  Wire.begin(sda, scl);
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static void findDisplay() {
  const int orders[2][2] = {{5, 4}, {4, 5}};
  const uint8_t addrs[2] = {0x3C, 0x3D};
  for (auto &o : orders)
    for (uint8_t a : addrs)
      if (answers(o[0], o[1], a)) {
        oledSda = o[0];
        oledScl = o[1];
        oledAddr = a;
        display = new SSD1306Wire(a, o[0], o[1]);
        display->init();
        display->flipScreenVertically();
        display->setFont(ArialMT_Plain_10);
        display->setTextAlignment(TEXT_ALIGN_LEFT);
        return;
      }
}

static void draw() {
  if (!display) return;
  char line[40];
  display->clear();
  snprintf(line, sizeof line, "ESP-NOW ch %d  %s", RADIO_CHANNEL, modeName);
  display->drawString(0, 0, line);
  snprintf(line, sizeof line, "sent %u  heard %u", (unsigned)sent, (unsigned)heard);
  display->drawString(0, 13, line);
  if (heard == 0) {
    display->drawString(0, 26, "no wand heard yet");
  } else {
    snprintf(line, sizeof line, "last #%u  %u s ago", (unsigned)lastSeq, (unsigned)((millis() - lastHeardAt) / 1000));
    display->drawString(0, 26, line);
    snprintf(line, sizeof line, "wand got %u of mine", (unsigned)wandHeard);
    display->drawString(0, 39, line);
  }
  if (analogMoved) snprintf(line, sizeof line, "joy: A0 %d (rest %d)", analogNow, analogRest);
  else if (changedPin < 0) snprintf(line, sizeof line, "joy: push each way");
  else snprintf(line, sizeof line, "joy: GPIO %d went %s", changedPin, changedTo ? "high" : "low");
  display->drawString(0, 52, line);
  display->display();
}

static void halt(const char *why) {
  for (;;) {
    Serial.printf("STOPPED: %s\n", why);
    if (display) {
      display->clear();
      display->drawString(0, 0, "STOPPED");
      display->drawString(0, 13, why);
      display->display();
    }
    delay(2000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\n\nRadio test, remote side (ESP8266)\n");

  findDisplay();
  if (display) Serial.printf("OLED found at 0x%02X with SDA on GPIO %d and SCL on GPIO %d\n", oledAddr, oledSda, oledScl);
  else Serial.printf("OLED NOT found on GPIO 4 and 5 in either order\n");

  for (int i = 0; i < pinCount; i++) {
    // GPIO 15 has a pull-down on the board and GPIO 16 has no pull-up to switch on.
    pinMode(pins[i], pins[i] >= 15 ? INPUT : INPUT_PULLUP);
    pinState[i] = digitalRead(pins[i]);
  }
  analogRest = analogRead(A0);

  WiFi.persistent(false);
#ifdef REMOTE_AP_STA
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("radio-test", nullptr, RADIO_CHANNEL, 1);
#else
  WiFi.mode(WIFI_STA);
#endif
  WiFi.disconnect();
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  wifi_set_channel(RADIO_CHANNEL);

  if (esp_now_init() != 0) halt("esp_now_init failed");
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(onReceive);
  if (esp_now_add_peer(everyone, ESP_NOW_ROLE_COMBO, RADIO_CHANNEL, nullptr, 0) != 0) halt("add_peer failed");

  Serial.printf("address %s, channel %d (asked for %d), Wi-Fi mode %s\n", WiFi.macAddress().c_str(), wifi_get_channel(),
                RADIO_CHANNEL, modeName);
  Serial.printf("joystick pins watched: 0 2 3 12 13 14 15 16, now reading");
  for (int i = 0; i < pinCount; i++) Serial.printf(" %d", pinState[i]);
  Serial.printf(", analogue pin at rest %d\n", analogRest);
}

void loop() {
  static uint32_t nextSend = 0;
  static uint32_t nextDraw = 0;

  for (int i = 0; i < pinCount; i++) {
    bool now = digitalRead(pins[i]);
    if (now == pinState[i]) continue;
    pinState[i] = now;
    changedPin = pins[i];
    changedTo = now;
    analogMoved = false;
    Serial.printf("joystick: GPIO %d went %s\n", pins[i], now ? "high" : "low");
  }

  // The analogue pin, 20 times a second (reading it faster upsets the radio).
  static uint32_t nextAnalog = 0;
  if ((int32_t)(millis() - nextAnalog) >= 0) {
    nextAnalog = millis() + 50;
    int a = analogRead(A0);
    bool away = abs(a - analogRest) > 100;
    if (away && (!analogMoved || abs(a - analogNow) > 100)) Serial.printf("joystick: analogue pin %d (rest %d)\n", a, analogRest);
    if (away) {
      analogMoved = true;
      analogNow = a;
    }
  }

  if ((int32_t)(millis() - nextSend) >= 0) {
    nextSend = millis() + 1000;
    TestMsg m;
    m.magic = TEST_MAGIC;
    m.from = FROM_REMOTE;
    m.seq = ++sent;
    m.heard = heard;
    m.lastSeq = lastSeq;
    if (esp_now_send(everyone, (uint8_t *)&m, sizeof m) != 0) sendErrors++;

    if (heard == 0) {
      Serial.printf("sent %u | nothing heard from a wand yet", (unsigned)sent);
    } else {
      Serial.printf("sent %u | heard %u, last #%u from %02X:%02X:%02X:%02X:%02X:%02X | wand got %u of mine", (unsigned)sent,
                    (unsigned)heard, (unsigned)lastSeq, lastFrom[0], lastFrom[1], lastFrom[2], lastFrom[3], lastFrom[4],
                    lastFrom[5], (unsigned)wandHeard);
    }
    if (sendErrors) Serial.printf(" | %u send errors", (unsigned)sendErrors);
    Serial.println();
  }

  if ((int32_t)(millis() - nextDraw) >= 0) {
    nextDraw = millis() + 100;
    draw();
  }
  delay(5);
}

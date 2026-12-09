// The parent's remote: the WeMos ESP8266 board with OLED, joystick and cell.
// What it knows and does is in lib/core (class RemoteModel); this file is the
// screen, the joystick and the radio.
//
// Joystick: up and down move the marker, a press chooses, left goes back one
// level, a long press goes to the home screen. "Right" is not connected on
// this board.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <SSD1306Wire.h>
#include <Wire.h>
#include <espnow.h>

#include "button.h"
#include "config.h"
#include "protocol.h"
#include "remote_model.h"

// Found with spikes/espnow on 4 December.
static const int PIN_OLED_SDA = 5, PIN_OLED_SCL = 4;
static const int PIN_UP = 12, PIN_DOWN = 13, PIN_LEFT = 0, PIN_PRESS = 14;
// The small light on the board, lit when the pin is low. What it says is in
// RemoteModel::lamp.
static const int PIN_LAMP = 16;
static const int LAMP_ON = LOW, LAMP_OFF = HIGH;

static uint8_t everyone[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static SSD1306Wire display(0x3C, PIN_OLED_SDA, PIN_OLED_SCL);
static RemoteModel model;
static Button up, down, left, press;

// Filled by the radio callback, emptied by the loop. The ESP8266 has one core
// and the callback runs between loop passes, so no lock is needed.
struct Heard {
  uint8_t from[6];
  Message msg;  // a wand's heartbeat, or the State of the other remote
};
static Heard inbox[8];
static volatile uint8_t inboxCount = 0;

static void onReceive(uint8_t* mac, uint8_t* data, uint8_t len) {
  Message m;
  if (!decodeMessage(data, len, m) || (m.type != MsgType::Heartbeat && m.type != MsgType::State)) return;
  if (inboxCount >= 8) return;
  memcpy(inbox[inboxCount].from, mac, 6);
  inbox[inboxCount].msg = m;
  inboxCount = inboxCount + 1;
}

// Where the home screen's columns start: who, effect, mode. The percentage is
// set against the right edge.
static const int HOME_COLUMNS[3] = {0, 14, 54};

static void draw(uint32_t now) {
  static char lines[REMOTE_LINES][REMOTE_LINE];
  model.screen(now, lines);
  display.clear();
  for (uint8_t i = 0; i < REMOTE_LINES; i++) {
    const int y = i * 13;
    char* cell = lines[i];
    for (int column = 0; cell; column++) {
      char* tab = strchr(cell, '\t');
      if (tab) *tab = 0;
      if (column < 3) {
        display.setTextAlignment(TEXT_ALIGN_LEFT);
        display.drawString(HOME_COLUMNS[column], y, cell);
      } else {
        display.setTextAlignment(TEXT_ALIGN_RIGHT);
        display.drawString(127, y, cell);
      }
      cell = tab ? tab + 1 : nullptr;
    }
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  for (int pin : {PIN_UP, PIN_DOWN, PIN_LEFT, PIN_PRESS}) pinMode(pin, INPUT_PULLUP);
  pinMode(PIN_LAMP, OUTPUT);
  digitalWrite(PIN_LAMP, LAMP_OFF);

  display.init();
  display.flipScreenVertically();
  display.setFont(ArialMT_Plain_10);
  display.setTextAlignment(TEXT_ALIGN_LEFT);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  wifi_set_channel(RADIO_CHANNEL);
  const bool ok = esp_now_init() == 0;
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
  esp_now_register_recv_cb(onReceive);
  esp_now_add_peer(everyone, ESP_NOW_ROLE_COMBO, RADIO_CHANNEL, nullptr, 0);
  Serial.printf("\nRemote %s, radio %s\n", WiFi.macAddress().c_str(), ok ? "on" : "FAILED");
}

void loop() {
  static uint32_t nextDraw = 0;
  const uint32_t now = millis();

  noInterrupts();
  Heard heard[8];
  const uint8_t n = inboxCount;
  memcpy(heard, inbox, sizeof heard);
  inboxCount = 0;
  interrupts();
  for (uint8_t i = 0; i < n; i++) {
    if (heard[i].msg.type == MsgType::Heartbeat) model.onHeartbeat(heard[i].from, heard[i].msg.heartbeat, now);
    if (heard[i].msg.type == MsgType::State) model.onState(heard[i].msg.state, now);
  }
  model.tick(now);

  if (up.update(digitalRead(PIN_UP) == LOW, now) == ButtonEvent::Short) model.key(RemoteKey::Up, now);
  if (down.update(digitalRead(PIN_DOWN) == LOW, now) == ButtonEvent::Short) model.key(RemoteKey::Down, now);
  if (left.update(digitalRead(PIN_LEFT) == LOW, now) == ButtonEvent::Short) model.key(RemoteKey::Left, now);
  const ButtonEvent p = press.update(digitalRead(PIN_PRESS) == LOW, now);
  if (p == ButtonEvent::Short) model.key(RemoteKey::Press, now);
  if (p == ButtonEvent::Long) model.key(RemoteKey::LongPress, now);

  // For testing from the laptop: u, d, l, p and P (long press) on the serial
  // line act as the joystick.
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == 'u') model.key(RemoteKey::Up, now);
    if (c == 'd') model.key(RemoteKey::Down, now);
    if (c == 'l') model.key(RemoteKey::Left, now);
    if (c == 'p') model.key(RemoteKey::Press, now);
    if (c == 'P') model.key(RemoteKey::LongPress, now);
  }

  Message m;
  while (model.nextOutgoing(now, m)) {
    uint8_t bytes[MESSAGE_MAX];
    const size_t len = encodeMessage(m, bytes);
    esp_now_send(everyone, bytes, len);
  }

  digitalWrite(PIN_LAMP, model.lamp(now) ? LAMP_ON : LAMP_OFF);

  if ((int32_t)(now - nextDraw) >= 0) {
    nextDraw = now + 100;
    draw(now);
  }

  // The screen's text on the serial line too, every two seconds.
  static uint32_t nextPrint = 0;
  if ((int32_t)(now - nextPrint) >= 0) {
    nextPrint = now + 2000;
    static char lines[REMOTE_LINES][REMOTE_LINE];
    model.screen(now, lines);
    for (uint8_t i = 0; i < REMOTE_LINES; i++) {
      for (char* c = lines[i]; *c; c++)
        if (*c == '\t') *c = ' ';
      Serial.printf("[%s] ", lines[i]);
    }
    Serial.println();
  }
  delay(5);
}

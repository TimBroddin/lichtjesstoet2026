// The main remote: an M5Stack Gray on the FACES base with the encoder panel.
// What it knows and does is in lib/core (class RemoteModel); this file is the
// screen, the knob, the three buttons and the radio.
//
// Knob: turn moves the marker, a press chooses, holding goes to the home
// screen. Buttons under the screen: A back, B home, C choose.
#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>

#include "../hw/radio.h"
#include "button.h"
#include "config.h"
#include "knob.h"
#include "protocol.h"
#include "remote_model.h"

// The encoder panel on the Core's own two-wire bus. Found with spikes/m5stack
// on 9 December: it answers at 0x5E and gives three bytes, at rest 0, 1, 255.
static const uint8_t PANEL = 0x5E;
static const uint32_t BUS_HZ = 100000;

static const uint8_t BRIGHT = 80, FAINT = 10;  // of 255
static const uint32_t IDLE_MS = 30000;

static RemoteModel model;
static Knob knob(KNOB_COUNTS_PER_CLICK);
static Button knobPress;
static M5Canvas strip(&M5.Display);
static uint32_t lastTouchMs = 0;

// ---- the panel ----
static bool panelThere = false;

// How far the knob turned since the last read, and whether it is pressed.
static bool panelRead(int& counts, bool& pressed) {
  uint8_t b[3] = {0, 1, 255};
  const bool ok = M5.In_I2C.start(PANEL, true, BUS_HZ) && M5.In_I2C.read(b, 3, true);
  M5.In_I2C.stop();
  if (!ok) return false;
  counts = (int8_t)b[0];
  pressed = b[1] == 0;
  // For bring-up: what the panel really says.
  static uint8_t lastPress = 1;
  if (b[0] != 0 || b[1] != lastPress) Serial.printf("knob %d %u %u\n", (int)(int8_t)b[0], b[1], b[2]);
  lastPress = b[1];
  return true;
}

static void panelLight(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
  const uint8_t bytes[4] = {index, r, g, b};
  if (M5.In_I2C.start(PANEL, false, BUS_HZ)) M5.In_I2C.write(bytes, 4);
  M5.In_I2C.stop();
}

// ---- the screen: the model's five lines, large ----
static const int STRIP_H = 44;
// Where the home screen's columns start: who, effect, mode. The percentage is
// set against the right edge.
static const int HOME_COLUMNS[3] = {6, 40, 140};

static void draw(uint32_t now) {
  static char lines[REMOTE_LINES][REMOTE_LINE];
  static char shown[REMOTE_LINES][REMOTE_LINE];
  static bool first = true;
  model.screen(now, lines);
  for (uint8_t i = 0; i < REMOTE_LINES; i++) {
    if (!first && strcmp(lines[i], shown[i]) == 0) continue;
    strcpy(shown[i], lines[i]);
    strip.fillSprite(TFT_BLACK);
    char* cell = lines[i];
    for (int column = 0; cell; column++) {
      char* tab = strchr(cell, '\t');
      if (tab) *tab = 0;
      if (column < 3) {
        strip.setTextDatum(middle_left);
        strip.drawString(cell, HOME_COLUMNS[column], STRIP_H / 2);
      } else {
        strip.setTextDatum(middle_right);
        strip.drawString(cell, 314, STRIP_H / 2);
      }
      cell = tab ? tab + 1 : nullptr;
    }
    strip.pushSprite(0, 10 + i * STRIP_H);
  }
  first = false;
}

static void touched(uint32_t now) { lastTouchMs = now; }

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  cfg.internal_spk = false;  // no sound
  cfg.internal_imu = false;
  M5.begin(cfg);
  M5.Display.setBrightness(BRIGHT);
  M5.Display.fillScreen(TFT_BLACK);
  strip.setColorDepth(16);
  strip.createSprite(320, STRIP_H);
  strip.setFont(&fonts::DejaVu18);
  strip.setTextColor(TFT_WHITE);

  panelThere = M5.In_I2C.scanID(PANEL, BUS_HZ);
  if (panelThere) {
    for (uint8_t i = 0; i < 12; i++) panelLight(i, 0, 0, 0);
    // For bring-up: which light is 0, and which way do they run?
    panelLight(0, 40, 0, 0);
    panelLight(1, 0, 40, 0);
    panelLight(2, 0, 0, 40);
  }

  const bool ok = radioBegin();
  Serial.printf("\nRemote (M5Stack) %s, radio %s, knob panel %s\n", WiFi.macAddress().c_str(), ok ? "on" : "FAILED",
                panelThere ? "found" : "NOT FOUND");
}

void loop() {
  const uint32_t now = millis();
  M5.update();

  Received heard[8];
  const uint8_t n = radioTake(heard, 8);
  for (uint8_t i = 0; i < n; i++) {
    if (heard[i].msg.type == MsgType::Heartbeat) model.onHeartbeat(heard[i].from, heard[i].msg.heartbeat, now);
    if (heard[i].msg.type == MsgType::State) model.onState(heard[i].msg.state, now);  // the other remote
  }
  model.tick(now);

  // The knob. A panel that stops answering is tried again once a second.
  static uint32_t nextPanelTry = 0;
  if (panelThere || (int32_t)(now - nextPanelTry) >= 0) {
    int counts = 0;
    bool pressed = false;
    panelThere = panelRead(counts, pressed);
    if (!panelThere) nextPanelTry = now + 1000;
    else {
      int clicks = knob.turn(counts * KNOB_CLOCKWISE);
      if (clicks) touched(now);
      for (; clicks > 0; clicks--) model.key(RemoteKey::Down, now);
      for (; clicks < 0; clicks++) model.key(RemoteKey::Up, now);
      const ButtonEvent e = knobPress.update(pressed, now);
      if (pressed) touched(now);
      if (e == ButtonEvent::Short) model.key(RemoteKey::Press, now);
      if (e == ButtonEvent::Long) model.key(RemoteKey::LongPress, now);
    }
  }

  if (M5.BtnA.wasPressed()) touched(now), model.key(RemoteKey::Left, now);
  if (M5.BtnB.wasPressed()) touched(now), model.key(RemoteKey::LongPress, now);
  if (M5.BtnC.wasPressed()) touched(now), model.key(RemoteKey::Press, now);

  // For testing from the laptop: u, d, l, p and P (long press) on the serial
  // line act as the knob and buttons.
  while (Serial.available()) {
    const int c = Serial.read();
    touched(now);
    if (c == 'u') model.key(RemoteKey::Up, now);
    if (c == 'd') model.key(RemoteKey::Down, now);
    if (c == 'l') model.key(RemoteKey::Left, now);
    if (c == 'p') model.key(RemoteKey::Press, now);
    if (c == 'P') model.key(RemoteKey::LongPress, now);
  }

  Message m;
  while (model.nextOutgoing(now, m)) radioSend(m);

  static uint8_t brightness = BRIGHT;
  const uint8_t wanted = now - lastTouchMs >= IDLE_MS ? FAINT : BRIGHT;
  if (wanted != brightness) M5.Display.setBrightness(brightness = wanted);

  static uint32_t nextDraw = 0;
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

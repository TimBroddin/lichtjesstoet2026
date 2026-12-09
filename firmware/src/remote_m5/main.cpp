// The main remote: an M5Stack Gray on the FACES base with the encoder panel.
// What it knows and does is in lib/core (class RemoteModel); this file is the
// screen, the knob, the three buttons and the radio.
//
// Knob: turn moves the marker, a press chooses, holding goes to the home
// screen. Buttons under the screen, left to right: on the home screen
// everyone together, the show, the next effect; elsewhere back, home, choose.
#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <WiFi.h>

#include "../hw/radio.h"
#include "button.h"
#include "config.h"
#include "draw.h"
#include "knob.h"
#include "protocol.h"
#include "remote_model.h"
#include "remote_ring.h"

// The encoder panel on the Core's own two-wire bus. Found with spikes/m5stack
// on 9 December: it answers at 0x5E and gives three bytes, at rest 0, 1, 255.
static const uint8_t PANEL = 0x5E;
static const uint32_t BUS_HZ = 100000;

static const uint8_t BRIGHT = 80, FAINT = 10;  // of 255
static const uint32_t IDLE_MS = 30000;

static RemoteModel model;
static Knob knob(KNOB_COUNTS_PER_CLICK);
static Button knobPress;
static uint32_t lastTouchMs = 0;

// ---- the panel ----
static bool panelThere = false;

// How far the knob turned since the last read, and whether it is pressed.
static bool panelRead(int& counts, bool& pressed) {
  uint8_t b[3] = {0, 1, 255};
  const bool ok = M5.In_I2C.start(PANEL, true, BUS_HZ) && M5.In_I2C.read(b, 3, true);
  M5.In_I2C.stop();
  if (!ok || b[1] > 1) return false;  // byte 1 is 0 or 1; anything else is not the panel talking
  counts = (int8_t)b[0];
  pressed = b[1] == 0;
  return true;
}

static void panelLight(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
  const uint8_t bytes[4] = {index, r, g, b};
  if (M5.In_I2C.start(PANEL, false, BUS_HZ)) M5.In_I2C.write(bytes, 4);
  M5.In_I2C.stop();
}

// ---- the lights around the knob ----
// Ring light 0 is at 12 o'clock and the ring runs clockwise; the panel's own
// numbering is in config.h.
static void ringShow(const Rgb ring[RING_LIGHTS]) {
  static Rgb shown[RING_LIGHTS];
  static bool first = true;
  for (uint8_t i = 0; i < RING_LIGHTS; i++) {
    if (!first && ring[i] == shown[i]) continue;
    shown[i] = ring[i];
    const int at = ((RING_FIRST + RING_CLOCKWISE * (int)i) % RING_LIGHTS + RING_LIGHTS) % RING_LIGHTS;
    panelLight((uint8_t)at, ring[i].r, ring[i].g, ring[i].b);
  }
  first = false;
}

static void touched(uint32_t now) { lastTouchMs = now; }

// A button under the screen counts once it has been down for 40 ms. On the
// home screen each one sends something to every wand, so a short false press
// (this board's left button is known for them while the radio is on) must
// not get through.
static const uint32_t BUTTON_DOWN_MS = 40;
struct HeldButton {
  bool down = false, counted = false;
  uint32_t since = 0;
  bool update(bool pressed, uint32_t now) {
    if (!pressed) return down = counted = false;
    if (!down) down = true, since = now;
    if (counted || now - since < BUTTON_DOWN_MS) return false;
    return counted = true;
  }
};
static HeldButton buttonA, buttonB, buttonC;

// ---- how long it ran ----
// The board cannot tell its cell well enough to say how long it will last, so
// it keeps the minutes it has been on. After a run of ten minutes or more that
// number is kept as "the last run" and printed at the next start: run it empty
// once, plug it in, and the serial line says how long the cell lasted.
static Preferences store;
static const uint32_t RUN_WORTH_KEEPING_MIN = 10;

static uint32_t lastRunMinutes() {
  store.begin("remote", false);
  const uint32_t ended = store.getUInt("now", 0);
  if (ended >= RUN_WORTH_KEEPING_MIN) store.putUInt("last", ended);
  store.putUInt("now", 0);
  return store.getUInt("last", 0);
}

static void keepRunMinutes(uint32_t now) {
  static uint32_t kept = 0;
  const uint32_t minutes = now / 60000;
  if (minutes != kept) store.putUInt("now", kept = minutes);
}

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  cfg.internal_spk = false;  // no sound
  cfg.internal_imu = false;
  M5.begin(cfg);
  M5.Display.setBrightness(BRIGHT);
  drawBegin();

  panelThere = M5.In_I2C.scanID(PANEL, BUS_HZ);

  const bool ok = radioBegin();
  Serial.printf("\nRemote (M5Stack) %s, radio %s, knob panel %s, last run %u min\n", WiFi.macAddress().c_str(), ok ? "on" : "FAILED",
                panelThere ? "found" : "NOT FOUND", (unsigned)lastRunMinutes());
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
  keepRunMinutes(now);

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

  if (buttonA.update(M5.BtnA.isPressed(), now)) touched(now), model.key(RemoteKey::ButtonA, now);
  if (buttonB.update(M5.BtnB.isPressed(), now)) touched(now), model.key(RemoteKey::ButtonB, now);
  if (buttonC.update(M5.BtnC.isPressed(), now)) touched(now), model.key(RemoteKey::ButtonC, now);

  // For testing from the laptop: u, d, l, p and P (long press) on the serial
  // line act as the knob, and a, b and c as the three buttons.
  while (Serial.available()) {
    const int c = Serial.read();
    touched(now);
    if (c == 'u') model.key(RemoteKey::Up, now);
    if (c == 'd') model.key(RemoteKey::Down, now);
    if (c == 'l') model.key(RemoteKey::Left, now);
    if (c == 'p') model.key(RemoteKey::Press, now);
    if (c == 'P') model.key(RemoteKey::LongPress, now);
    if (c == 'a') model.key(RemoteKey::ButtonA, now);
    if (c == 'b') model.key(RemoteKey::ButtonB, now);
    if (c == 'c') model.key(RemoteKey::ButtonC, now);
  }

  Message m;
  while (model.nextOutgoing(now, m)) radioSend(m);

  static RemoteView view;
  model.view(now, view);

  // The lights around the knob.
  if (panelThere) {
    Rgb ring[RING_LIGHTS];
    remoteRing(view, now, ring);
    ringShow(ring);
  }

  // A faint screen after a while without a turn or a press, and as long as
  // the wands are set to dark.
  static uint8_t brightness = BRIGHT;
  const uint8_t wanted = now - lastTouchMs >= IDLE_MS || view.light == LIGHT_DARK ? FAINT : BRIGHT;
  if (wanted != brightness) M5.Display.setBrightness(brightness = wanted);

  // The remote's own cell, as far as the board can tell (steps of 25).
  static int ownCell = -1;
  static uint32_t nextCell = 0;
  if ((int32_t)(now - nextCell) >= 0) {
    nextCell = now + 10000;
    ownCell = (int)M5.Power.getBatteryLevel();
  }

  static uint32_t nextDraw = 0;
  if ((int32_t)(now - nextDraw) >= 0) {
    nextDraw = now + 50;
    drawScreen(view, ownCell);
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

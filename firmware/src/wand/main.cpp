// The wand. Everything it decides is in lib/core (class Wand); this file only
// carries data between the hardware and that.
//
// It runs with parts missing: no motion sensor gives a wand without motion,
// no panel just sends bytes to nothing, no cell means no battery handling.
#include <Arduino.h>
#include <esp_mac.h>

#include "../hw/battery_adc.h"
#include "../hw/imu.h"
#include "../hw/led_output.h"
#include "../hw/radio.h"
#include "../hw/settings.h"
#include "config.h"
#include "motion.h"
#include "power.h"
#include "wand.h"
#include "wire_bytes.h"

static Wand* wand = nullptr;
static MotionTracker tracker;
static WandOutputs out;
static uint8_t wire[WIRE_BYTES];
static bool haveImu = false;
static bool haveRadio = false;
static int32_t batteryMv = -1;   // a reading not yet given to the wand
static uint32_t lastBatteryMs = 0;
static uint32_t lastImuMs = 0;

static const char* levelName(BatteryLevel l) {
  switch (l) {
    case BatteryLevel::Normal: return "normal";
    case BatteryLevel::Dim: return "dim";
    case BatteryLevel::Warn: return "warn";
    default: return "DARK";
  }
}

// The reading is taken with the LEDs dark, so the load does not pull it down.
static void readBattery() {
  memset(wire, 0, sizeof wire);
  ledShow(wire);
  delay(BATTERY_SETTLE_MS);
  batteryMv = batteryReadMv();
  lastBatteryMs = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  ledBegin();
  batteryBegin();
  readBattery();

  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  haveImu = imuBegin();
  haveRadio = radioBegin();
  static Wand theWand(settingsLoad(), mac);
  wand = &theWand;

  Serial.printf("\nWand %02X:%02X:%02X:%02X:%02X:%02X  sensor %s  radio %s  cell %d mV\n", mac[0], mac[1], mac[2], mac[3],
                mac[4], mac[5], haveImu ? "found" : "NOT FOUND (no motion)", haveRadio ? "on" : "FAILED", (int)batteryMv);
}

void loop() {
  static uint32_t nextFrameUs = micros();
  static uint32_t frames = 0, lastReportMs = 0;
  static uint8_t lastCap = 255;

  // Wait for the frame's turn; if the loop fell behind, start again from now.
  int32_t wait = (int32_t)(nextFrameUs - micros());
  if (wait > 0) delayMicroseconds((uint32_t)wait);
  else if (wait < -(int32_t)FRAME_US) nextFrameUs = micros();
  nextFrameUs += FRAME_US;

  const uint32_t now = millis();
  if (now - lastBatteryMs >= BATTERY_EVERY_MS) readBattery();

  Motion motion = NO_SENSOR_MOTION;
  ImuSample sample;
  if (haveImu && imuRead(sample)) {
    motion = tracker.update(sample, lastImuMs ? now - lastImuMs : 16);
    lastImuMs = now;
  }

  Received rx[8];
  const uint8_t rxCount = haveRadio ? radioTake(rx, 8) : 0;

  // For testing without a button: 's' on the serial line is a short press,
  // 'l' a long one.
  static uint32_t fakePressUntil = 0;
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == 's') fakePressUntil = now + 150;
    if (c == 'l') fakePressUntil = now + LONG_PRESS_MS + 300;
  }
  const bool buttonDown = digitalRead(PIN_BUTTON) == LOW || (int32_t)(fakePressUntil - now) > 0;

  wand->tick({now, buttonDown, motion, batteryMv, rx, rxCount}, out);
  batteryMv = -1;

  // The cap first, then the light level: the cap alone already dims a full
  // frame to about a tenth, so a level applied before it would change nothing.
  encodeWire(out.frame, out.star, WIRE_FORMAT, wire);
  lastCap = capScale(wire, WIRE_BYTES, POWER_MODEL);
  scaleWire(wire, WIRE_BYTES, lastCap);
  scaleWire(wire, WIRE_BYTES, out.brightness);
  ledShow(wire);

  for (uint8_t i = 0; i < out.txCount; i++) radioSend(out.tx[i]);
  if (out.settingsChanged) settingsSave(wand->settings());

  frames++;
  if (now - lastReportMs >= 1000) {
    const Settings s = wand->settings();
    Serial.printf("%s  %s  colour %u  wands %u  light %u  battery %s  cap %u  level %u  up %.2f shake %.2f  %lu fps\n",
                  EFFECTS[s.effect]->name, s.solo ? "solo" : "together", s.colourIndex, wand->wandCount(now), wand->light(),
                  levelName(wand->batteryLevel()), lastCap, out.brightness, motion.up, motion.shake, (unsigned long)frames);
    frames = 0;
    lastReportMs = now;
  }
}

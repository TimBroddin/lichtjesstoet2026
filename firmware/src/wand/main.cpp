// The wand. Everything it decides is in lib/core (class Wand); this file only
// carries data between the hardware and that.
//
// It runs with parts missing: no motion sensor gives a wand without motion,
// no panel just sends bytes to nothing, no cell means no battery handling.
//
// Lights off: when the wand asks for sleep (button held three seconds), the
// board goes into deep sleep with the LEDs black. A press on the button wakes
// it, which is a restart. The LEDs still draw their idle current while dark,
// so this is not a replacement for the switch.
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_mac.h>
#include <esp_sleep.h>

#include "../hw/battery_adc.h"
#include "../hw/imu.h"
#include "../hw/led_output.h"
#include "../hw/radio.h"
#include "../hw/settings.h"
#include "config.h"
#include "motion.h"
#include "output.h"
#include "power.h"
#include "wand.h"
#include "wire_bytes.h"

static Wand* wand = nullptr;
static MotionTracker tracker;
static WandOutputs out;
static uint8_t wire[WIRE_BYTES];
static uint8_t fadeWire[WIRE_BYTES];  // working space for a fade
static bool haveImu = false;
static bool haveRadio = false;
static int32_t batteryMv = -1;   // a reading not yet given to the wand
static uint32_t lastBatteryMs = 0;
static uint32_t lastImuMs = 0;
// After a wake by the button, that press is still held. It is not passed on
// until the button has been let go, or it would start colour picking.
static bool ignoreButton = false;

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

// Black LEDs, then deep sleep until the button is pressed. Does not return:
// waking is a restart.
static void lightsOff() {
  memset(wire, 0, sizeof wire);
  ledShow(wire);
  // The button is still held from the gesture. Wait until it has been up for
  // 50 ms, or the sleep would end at once.
  for (uint32_t upSince = millis(); millis() - upSince < 50; delay(5))
    if (digitalRead(PIN_BUTTON) == LOW) upSince = millis();
  Serial.println("Lights off. Press the button to wake.");
  Serial.flush();

  // Hold the data line low, so the sleeping board cannot feed noise to the LEDs.
  pinMode(PIN_LED_DATA, OUTPUT);
  digitalWrite(PIN_LED_DATA, LOW);
  gpio_hold_en((gpio_num_t)PIN_LED_DATA);

  rtc_gpio_pullup_en((gpio_num_t)PIN_BUTTON);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BUTTON);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BUTTON, 0);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  // Give both pins back after a sleep; this does nothing on a normal start.
  gpio_hold_dis((gpio_num_t)PIN_LED_DATA);
  rtc_gpio_deinit((gpio_num_t)PIN_BUTTON);
  ignoreButton = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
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

  if (ignoreButton) Serial.println("\nWoken by the button.");
  Serial.printf("\nWand %02X:%02X:%02X:%02X:%02X:%02X  sensor %s  radio %s  cell %d mV\n", mac[0], mac[1], mac[2], mac[3],
                mac[4], mac[5], !haveImu ? "NOT FOUND (no motion)" : imuWiresSwapped() ? "found (board listed as data wires swapped)" : "found", haveRadio ? "on" : "FAILED", (int)batteryMv);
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
  // 'l' a long one, 'o' the three-second hold for lights off. 'r' is the wand
  // being raised, for a board without a sensor.
  static uint32_t fakePressUntil = 0;
  while (Serial.available()) {
    const int c = Serial.read();
    if (c == 'r') motion.raise = true;
    if (c == 's') fakePressUntil = now + 150;
    if (c == 'l') fakePressUntil = now + LONG_PRESS_MS + 300;
    if (c == 'o') fakePressUntil = now + OFF_PRESS_MS + 300;
  }
  bool realDown = digitalRead(PIN_BUTTON) == LOW;
  if (ignoreButton) {
    if (!realDown) ignoreButton = false;
    realDown = false;
  }
  const bool buttonDown = realDown || (int32_t)(fakePressUntil - now) > 0;

  wand->tick({now, buttonDown, motion, batteryMv, rx, rxCount}, out);
  batteryMv = -1;

  // The cap first, then the light level: the cap alone already dims a full
  // frame to about a tenth, so a level applied before it would change nothing.
  lastCap = buildWire(out, WIRE_FORMAT, POWER_MODEL, wire, fadeWire);
  ledShow(wire);

  for (uint8_t i = 0; i < out.txCount; i++) radioSend(out.tx[i]);
  if (out.settingsChanged) settingsSave(wand->settings());
  if (out.sleep) lightsOff();

  frames++;
  if (now - lastReportMs >= 1000) {
    const Settings s = wand->settings();
    Serial.printf("%c  %s  %s  colour %u  star %u  wands %u  light %u  auto %u  battery %s  cap %u  level %u  up %.2f move %.2f twist %.0f  %lu fps\n",
                  s.name ? s.name : '-', EFFECTS[s.effect]->name, s.solo ? "solo" : "together", s.colourIndex, s.star, wand->wandCount(now), wand->light(), wand->autoMinutes(),
                  levelName(wand->batteryLevel()), lastCap, out.brightness, motion.up, motion.movement, motion.twist, (unsigned long)frames);
    frames = 0;
    lastReportMs = now;
  }
}

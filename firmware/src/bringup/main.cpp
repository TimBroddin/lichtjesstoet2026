// Test patterns for a freshly wired wand. Four phases of 6 seconds, repeated:
//   Ends   the ring at the handle red, the ring at the tip blue, one green
//          line from end to end
//   Star   the star red, then green, blue, white
//   Count  one white pixel walking round the ring at the handle
//   Load   everything white (the power cap dims it): measure the current
// While the button is held, the panel and the star are green instead, so the
// button can be checked without a computer.
// It prints the phase, the cell voltage and the motion sensor once a second.
#include <Arduino.h>

#include "../hw/battery_adc.h"
#include "../hw/imu.h"
#include "../hw/led_output.h"
#include "config.h"
#include "power.h"
#include "wire_bytes.h"

static uint8_t wire[WIRE_BYTES];
static bool haveImu = false;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  ledBegin();
  batteryBegin();
  haveImu = imuBegin();
  Serial.printf("\nBring-up. Motion sensor %s\n", haveImu ? "found" : "NOT found");
}

void loop() {
  static uint32_t lastPrint = 0;
  static const char* const NAMES[4] = {"Ends", "Star", "Count", "Load"};
  const uint32_t now = millis();
  const uint8_t phase = (now / 6000) % 4;
  const uint32_t t = now % 6000;

  Frame f;
  Star s;
  f.fill({0, 0, 0});
  s.fill({0, 0, 0, 0});
  if (phase == 0) {
    for (uint8_t along = 0; along < ALONG; along++) f.at(0, along) = {0, 80, 0};
    f.ring(0, {120, 0, 0});
    f.ring(ALONG - 1, {0, 0, 120});
  } else if (phase == 1) {
    static const Rgbw STEPS[4] = {{120, 0, 0, 0}, {0, 120, 0, 0}, {0, 0, 120, 0}, {0, 0, 0, 120}};
    s.fill(STEPS[(t / 1500) % 4]);
  } else if (phase == 2) {
    f.at((uint8_t)((t / 750) % AROUND), 0) = {120, 120, 120};
  } else {
    f.fill({255, 255, 255});
    s.fill({255, 255, 255, 255});
  }

  const bool buttonDown = digitalRead(PIN_BUTTON) == LOW;
  if (buttonDown) {
    f.fill({0, 40, 0});
    s.fill({0, 120, 0, 0});
  }

  encodeWire(f, s, WIRE_FORMAT, wire);
  const uint32_t wantedUa = estimateUa(wire, WIRE_BYTES, POWER_MODEL);
  const uint8_t cap = capScale(wire, WIRE_BYTES, POWER_MODEL);
  scaleWire(wire, WIRE_BYTES, cap);
  ledShow(wire);

  if (now - lastPrint >= 1000) {
    lastPrint = now;
    Serial.printf("%-5s  cell %u mV (read under load)  wanted %lu mA, cap %u/255 -> %lu mA  button %s", NAMES[phase],
                  batteryReadMv(), (unsigned long)(wantedUa / 1000), cap,
                  (unsigned long)(estimateUa(wire, WIRE_BYTES, POWER_MODEL) / 1000),
                  buttonDown ? "DOWN" : "up");
    ImuSample m;
    if (haveImu && imuRead(m)) Serial.printf("  accel %.2f %.2f %.2f g  gyro %.0f %.0f %.0f", m.ax, m.ay, m.az, m.gx, m.gy, m.gz);
    Serial.println();
  }
  delay(16);
}

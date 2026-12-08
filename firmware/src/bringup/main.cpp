// Test patterns for a freshly wired wand. Four phases of 6 seconds, repeated:
//   Ends   the ring at the handle red, the ring at the tip blue, one green
//          line from end to end
//   Star   the star red, then green, blue, white
//   Count  one white pixel walking round the ring at the handle
//   Load   everything white (the power cap dims it): measure the current
// While the button is held, the panel and the star are green instead, so the
// button can be checked without a computer.
// It prints the phase, the cell voltage and the motion sensor once a second.
// While the sensor does not answer, it looks for it again every second and
// prints whether its two data wires are pulled up, which the sensor's own
// board does when it has power: that tells which wire to look at.
#include <Arduino.h>
#include <Wire.h>

#include "../hw/battery_adc.h"
#include "../hw/imu.h"
#include "../hw/led_output.h"
#include "config.h"
#include "power.h"
#include "wire_bytes.h"

static uint8_t wire[WIRE_BYTES];
static bool haveImu = false;

// Looks for the sensor again. If it is still missing, reports the level of
// both data lines with the board's weak pull-downs on: a line the sensor
// board holds high reads high, a line with no connection reads low.
static void findSensor() {
  haveImu = imuBegin();
  if (haveImu) {
    Serial.printf("Motion sensor found%s\n", imuWiresSwapped() ? " (this board is listed as having its two data wires swapped)" : "");
    return;
  }
  Wire.end();
  pinMode(PIN_SDA, INPUT_PULLDOWN);
  pinMode(PIN_SCL, INPUT_PULLDOWN);
  delay(2);
  const bool sda = digitalRead(PIN_SDA), scl = digitalRead(PIN_SCL);
  pinMode(PIN_SDA, INPUT);
  pinMode(PIN_SCL, INPUT);
  // Are the two lines joined to each other? Pull one low and see whether the
  // other follows.
  pinMode(PIN_SDA, OUTPUT);
  digitalWrite(PIN_SDA, LOW);
  pinMode(PIN_SCL, INPUT_PULLUP);
  delay(2);
  const bool joined = digitalRead(PIN_SCL) == LOW;
  pinMode(PIN_SDA, INPUT);
  pinMode(PIN_SCL, INPUT);
  // Does anything answer at any address, with the wires either way round?
  char found[64] = "";
  for (int way = 0; way < 2; way++) {
    Wire.begin(way ? PIN_SCL : PIN_SDA, way ? PIN_SDA : PIN_SCL, 100000);
    Wire.setTimeOut(20);
    for (uint8_t a = 0x08; a < 0x78; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0 && strlen(found) < sizeof found - 16)
        snprintf(found + strlen(found), 16, " 0x%02X%s", a, way ? "(swapped)" : "");
    }
    Wire.end();
  }
  Serial.printf("  no sensor: SDA (pin %d) %s, SCL (pin %d) %s, lines %s, answers:%s\n", PIN_SDA, sda ? "high" : "LOW", PIN_SCL,
                scl ? "high" : "LOW", joined ? "JOINED TO EACH OTHER" : "separate", found[0] ? found : " none");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  ledBegin();
  batteryBegin();
  haveImu = imuBegin();
  Serial.printf("\nBring-up. Motion sensor %s%s\n", haveImu ? "found" : "NOT found",
                haveImu && imuWiresSwapped() ? " (this board is listed as having its two data wires swapped)" : "");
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
    if (!haveImu) findSensor();
  }
  delay(16);
}

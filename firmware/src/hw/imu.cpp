#include "imu.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

static uint8_t address = 0;

static bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool swapped = false;

// Looks for the sensor with the two data lines on the given pins. The first
// try after the lines change over can fail, so it tries three times.
static bool probe(int sda, int scl) {
  Wire.begin(sda, scl, 400000);
  Wire.setTimeOut(20);
  for (int attempt = 0; attempt < 3; attempt++)
    for (uint8_t a : {0x68, 0x69}) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) {
        address = a;
        return true;
      }
    }
  Wire.end();
  return false;
}

bool imuBegin() {
  address = 0;
  // The two data wires are easy to solder the wrong way round, and hard to
  // take out again. Either way round works: the pins are just used swapped.
  swapped = false;
  if (!probe(PIN_SDA, PIN_SCL)) {
    if (!probe(PIN_SCL, PIN_SDA)) return false;
    swapped = true;
  }
  bool ok = writeRegister(0x6B, 0x01);  // wake up, clock from the gyro
  ok &= writeRegister(0x1A, 0x03);      // low-pass at 44 Hz
  ok &= writeRegister(0x1B, 0x10);      // gyro +-1000 degrees per second
  ok &= writeRegister(0x1C, 0x08);      // accelerometer +-4 g
  return ok;
}

bool imuWiresSwapped() { return swapped; }

bool imuRead(ImuSample& out) {
  if (!address) return false;
  Wire.beginTransmission(address);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(address, (uint8_t)14) != 14) return false;
  int16_t v[7];
  for (int16_t& x : v) {
    const uint8_t hi = Wire.read();
    x = (int16_t)(hi << 8 | Wire.read());
  }
  out.ax = v[0] / 8192.0f;
  out.ay = v[1] / 8192.0f;
  out.az = v[2] / 8192.0f;
  // v[3] is the temperature
  out.gx = v[4] / 32.8f;
  out.gy = v[5] / 32.8f;
  out.gz = v[6] / 32.8f;
  return true;
}

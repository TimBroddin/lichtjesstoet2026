#include "imu.h"

#include <Arduino.h>
#include <Wire.h>
#include <esp_mac.h>

#include <cstring>

#include "config.h"

static uint8_t address = 0;

static bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

// Boards whose sensor has its two data wires soldered the other way round
// (SDA wire on the SCL pin and the reverse), by hardware address. Only these
// boards use the pins swapped; every other board uses them as wired in the
// spec, so a swap on a new board shows up as "sensor not found".
//   B4:8A:0A:80:F6:48  wand 2, USB serial 5644017567 (found 8 December 2026)
static const uint8_t SWAPPED_BOARDS[][6] = {
    {0xB4, 0x8A, 0x0A, 0x80, 0xF6, 0x48},
};

static bool swapped = false;

bool imuBegin() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  swapped = false;
  for (const auto& board : SWAPPED_BOARDS)
    if (memcmp(mac, board, 6) == 0) swapped = true;

  Wire.begin(swapped ? PIN_SCL : PIN_SDA, swapped ? PIN_SDA : PIN_SCL, 400000);
  Wire.setTimeOut(20);
  address = 0;
  for (uint8_t a : {0x68, 0x69}) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      address = a;
      break;
    }
  }
  if (!address) return false;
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

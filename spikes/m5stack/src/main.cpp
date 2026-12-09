#include <M5Unified.h>

static bool answers[120];
static const uint32_t HZ = 100000;

// Addresses that belong to the Core itself: power chip, motion sensors, compass.
static bool ownAddress(int a) { return a == 0x75 || a == 0x68 || a == 0x69 || a == 0x6C || a == 0x10 || a == 0x0D || a == 0x0E; }

static void scan() {
  M5.In_I2C.scanID(answers, HZ);
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setCursor(0, 0);
  M5.Display.printf("board %d  imu %d\n", (int)M5.getBoard(), (int)M5.Imu.getType());
  Serial.printf("board %d imu %d battery %d\n", (int)M5.getBoard(), (int)M5.Imu.getType(), (int)M5.Power.getBatteryLevel());
  Serial.print("i2c:");
  M5.Display.print("i2c:");
  for (int a = 0; a < 120; a++)
    if (answers[a]) {
      Serial.printf(" 0x%02X", a);
      M5.Display.printf(" %02X", a);
    }
  Serial.println();
  M5.Display.println();
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setTextSize(2);
  scan();
}

void loop() {
  static uint32_t nextScan = 5000;
  static long turned = 0;
  M5.update();
  if (M5.BtnA.wasPressed()) Serial.println("button A");
  if (M5.BtnB.wasPressed()) Serial.println("button B");
  if (M5.BtnC.wasPressed()) Serial.println("button C");
  if (millis() >= nextScan) {
    nextScan = millis() + 5000;
    scan();
    M5.Display.printf("turned %ld\n", turned);
  }
  for (int a = 8; a < 120; a++) {
    if (!answers[a] || ownAddress(a)) continue;
    static uint8_t last[120][3];
    uint8_t now[3] = {0, 0, 0};
    if (!M5.In_I2C.start(a, true, HZ)) continue;
    M5.In_I2C.read(now, 3, true);
    M5.In_I2C.stop();
    if (memcmp(now, last[a], 3) != 0 || now[0] != 0) {
      memcpy(last[a], now, 3);
      turned += (int8_t)now[0];
      Serial.printf("0x%02X: %3u %3u %3u   turned %ld\n", a, now[0], now[1], now[2], turned);
    }
  }
  delay(20);
}

// The bytes are clocked out by the ESP32's RMT unit through the Arduino core's
// own RMT calls, the same way the core drives its single RGB LED. No LED
// library: the stream mixes three-byte and four-byte LEDs, and the colour
// order, brightness and power cap are all done before this point.
#include "led_output.h"

#include <Arduino.h>

#include "config.h"

// One RMT tick is 0.1 us. WS2812B: a 0 is 0.4 us high + 0.8 us low, a 1 is
// 0.8 us high + 0.4 us low. The SK6812 LEDs of the star accept the same.
static rmt_data_t symbols[WIRE_BYTES * 8];
static bool ready = false;

void ledBegin() {
  ready = rmtInit(PIN_LED_DATA, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_4, 10000000);
  if (ready) rmtSetEOT(PIN_LED_DATA, LOW);
  if (!ready) Serial.println("LED output: rmtInit failed");
}

void ledShow(const uint8_t wire[WIRE_BYTES]) {
  if (!ready) return;
  rmt_data_t* s = symbols;
  for (size_t i = 0; i < WIRE_BYTES; i++)
    for (int bit = 7; bit >= 0; bit--, s++) {
      const bool one = wire[i] & (1 << bit);
      s->level0 = 1;
      s->duration0 = one ? 8 : 4;
      s->level1 = 0;
      s->duration1 = one ? 4 : 8;
    }
  // Blocks for about 8 ms. The LEDs latch on the pause before the next frame.
  rmtWrite(PIN_LED_DATA, symbols, WIRE_BYTES * 8, RMT_WAIT_FOR_EVER);
}

// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "led.h"

namespace acid::hardware {

LedStrip::LedStrip(uint8_t ledPin, uint8_t pixelsPerBattery,
                   uint8_t batteryCount)
    : m_ledPin(ledPin), m_pixelsPerBattery(pixelsPerBattery) {
  m_strip = Adafruit_NeoPixel(batteryCount * pixelsPerBattery, m_ledPin,
                              NEO_RGB + NEO_KHZ800);
  m_strip.begin();
}

void LedStrip::SetLedStatus(uint8_t id, uint32_t color) {
  for (uint8_t i = id * m_pixelsPerBattery; i < m_pixelsPerBattery * (id + 1);
       i++) {
    m_strip.setPixelColor(i, color);
  }

  m_strip.show();
}
} // namespace acid::hardware

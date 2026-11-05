// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "led.h"

namespace acid::hardware {

LedStrip::LedStrip(uint8_t ledPin, uint8_t pixelsPerBattery,
                   uint8_t batteryCount)
    : m_ledPin(ledPin), m_pixelsPerBattery(pixelsPerBattery),
      m_batteryCount(batteryCount),
      m_strip(batteryCount * pixelsPerBattery, ledPin,
              NEO_RGB + NEO_KHZ800) {
  // Construct m_strip in place. Assigning a temporary Adafruit_NeoPixel here
  // would copy its pixel buffer pointer and then free that buffer when the
  // temporary is destroyed, leaving m_strip with a dangling pointer.
  m_strip.begin();
}

void LedStrip::SetLedStatus(uint8_t slot, uint32_t color) {
  if (slot >= m_batteryCount) {
    return;
  }

  const uint16_t start = static_cast<uint16_t>(slot) * m_pixelsPerBattery;
  const uint16_t end = start + m_pixelsPerBattery;

  for (uint16_t i = start; i < end; i++) {
    m_strip.setPixelColor(i, color);
  }
}

void LedStrip::Show() { m_strip.show(); }

uint8_t LedStrip::GetPin() const { return m_ledPin; }

uint8_t LedStrip::GetSlotCount() const { return m_batteryCount; }

} // namespace acid::hardware

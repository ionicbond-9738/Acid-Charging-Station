#pragma once
#include <Adafruit_NeoPixel.h>

namespace acid::hardware {

class LedStrip {
public:
  explicit LedStrip(uint8_t ledPin, uint8_t pixelsPerBattery,
                    uint8_t batteryCount);

  void SetLedStatus(uint8_t slot, uint32_t color);
  void Show();

  uint8_t GetPin() const;
  uint8_t GetSlotCount() const;

private:
  uint8_t m_ledPin;
  uint8_t m_pixelsPerBattery{};
  uint8_t m_batteryCount{};
  Adafruit_NeoPixel m_strip;
};

} // namespace acid::hardware

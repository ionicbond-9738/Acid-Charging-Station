#pragma once
#include <Adafruit_NeoPixel.h>
#include <charger.h>

namespace acid::hardware{

    class LedStrip
    {
        public:
            explicit LedStrip(uint8_t ledPin, uint8_t pixelsPerBattery, uint8_t batteryCount);
            void SetLedStatus(uint8_t id, uint32_t color);

        private:
        uint8_t m_ledPin;
        uint8_t m_pixelsPerBattery{};
        Adafruit_NeoPixel m_strip{};
    };


}

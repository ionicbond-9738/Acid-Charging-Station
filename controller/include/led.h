#pragma once
#include <Adafruit_NeoPixel.h>
#include <charger.h>

namespace acid::hardware{

    class Led
    {
        public:
            explicit Led(Charger charger,uint8_t ledPin, uint8_t pixelsPerBattery, uint8_t batteryCount);
            void SetAllLeds();

        private:
        uint8_t m_ledPin;
        Charger m_charger{};
        uint8_t m_pixelsPerBattery{};
        Adafruit_NeoPixel m_strip{};
    };


}
#include "led.h"

namespace acid::hardware
{

    Led::Led(Charger charger, uint8_t ledPin, uint8_t pixelsPerBattery, uint8_t batteryCount) : m_charger(charger), m_ledPin(ledPin), m_pixelsPerBattery(pixelsPerBattery)
    {
        m_strip = Adafruit_NeoPixel(batteryCount * pixelsPerBattery, m_ledPin, NEO_RGB + NEO_KHZ800);
        m_strip.begin();
    }

    void Led::SetAllLeds(){
        for(const Battery &battery: m_charger.GetBatteries()){
            for (uint8_t i = battery.GetID() * m_pixelsPerBattery; i < m_pixelsPerBattery * (battery.GetID() + 1); i++)
            {
                m_strip.setPixelColor(i, battery.GetChargingState().color);
            }
        }
        m_strip.show();
    }
}
#include "battery.h"
#include <Arduino.h>

#define R1 10
#define R2 33

namespace acid::hardware
{
    Battery::Battery(uint8_t id, uint8_t pin, BatteryStatus status) : m_id(id), m_measurePin(pin), m_status(status)
    {
        pinMode(m_measurePin, INPUT);
    }

    float Battery::GetLastVoltage() const
    {
        return m_lastVoltage;
    }

    float Battery::Measure()
    {
        m_lastVoltage = digitalRead(m_measurePin) * (R1 + R2) / R1;
    }

    uint8_t Battery::GetID() const
    {
        return m_id;
    }

    float Battery::GetWeight()
    {
        return m_status.weight * m_lastVoltage;
    }
    bool Battery::IsCharged()
    {
        const float chargedVoltage = 12.6;
        return Measure() >= chargedVoltage;
    }
    void Battery::SetStatus(BatteryStatus status)
    {
        m_status = status;
    }
    BatteryStatus Battery::GetStatus()
    {
        return m_status;
    }
}

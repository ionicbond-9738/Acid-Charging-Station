#include "relay.h"
#include <Arduino.h>

acid::hardware::Relay::Relay(uint8_t dataPin) : m_dataPin(dataPin)
{
    pinMode(m_dataPin, OUTPUT);
}

void acid::hardware::Relay::Set(bool active)
{
    m_active = active;
    digitalWrite(m_dataPin, active ? HIGH : LOW);
}

bool acid::hardware::Relay::getState() const
{
    return m_active;
}

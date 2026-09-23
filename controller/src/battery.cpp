// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "battery.h"
#include <Arduino.h>

#define R1 10
#define R2 33

namespace acid::hardware
{
  Battery::Battery(BatteryID_t id, uint8_t pin, BatteryStatus status)
      : m_id(id), m_measurePin(pin), m_status(status)
  {
    pinMode(m_measurePin, INPUT);
  }

  float Battery::GetLastVoltage() const { return m_lastVoltage; }

  float Battery::Measure()
  {
    m_lastVoltage = analogRead(m_measurePin) * (R1 + R2) / R1;
    return m_lastVoltage;
  }

  uint8_t Battery::GetID() const { return m_id; }

  float Battery::GetWeight() const { return m_status.weight * m_lastVoltage; }

  bool Battery::IsCharged()
  {
    const float chargedVoltage = 12.6;
    return Measure() >= chargedVoltage;
  }

  void Battery::SetStatus(BatteryStatus status) { m_status = status; }

  void Battery::SetChargingState(ChargingState state) { m_chargingState = state; }

  BatteryStatus Battery::GetStatus() const { return m_status; }
  ChargingState Battery::GetChargingState() const { return m_chargingState; }
} // namespace acid::hardware

// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "battery.h"
#include <Arduino.h>

namespace acid::hardware {

namespace {
constexpr float R1 = 10.0f;
constexpr float R2 = 33.0f;
constexpr float CUTOFF_VOLTAGE = 6.0f;
constexpr float CHARGED_VOLTAGE = 13.0f;
constexpr float ADC_REFERENCE = 5.0f;
constexpr float ADC_MAX = 1023.0f;
} // namespace

Battery::Battery(BatteryID id, uint8_t pin, BatteryStatus status)
    : m_id(id), m_measurePin(pin), m_status(status) {
  pinMode(m_measurePin, INPUT);
}

float Battery::GetLastVoltage() const { return m_lastVoltage; }

float Battery::Measure() {
  m_lastVoltage = analogRead(m_measurePin) * ADC_REFERENCE / ADC_MAX *
                  (R1 + R2) / R1;

  return m_lastVoltage;
}

uint8_t Battery::GetID() const { return m_id; }

float Battery::GetWeight() const { return m_status.weight * m_lastVoltage; }

bool Battery::IsCharged() const {
  return m_lastVoltage >= CHARGED_VOLTAGE;
}

bool Battery::IsDisconnected() const {
  return m_lastVoltage <= CUTOFF_VOLTAGE;
}

void Battery::SetStatus(BatteryStatus status) { m_status = status; }

void Battery::SetChargingState(ChargingState state) { m_chargingState = state; }

BatteryStatus Battery::GetStatus() const { return m_status; }
ChargingState Battery::GetChargingState() const { return m_chargingState; }

BatteryStatus BatteryStatus::FromByte(byte status) {
  if (status == 0) {
    return BatteryStatus::GOOD;
  } else if (status == 1) {
    return BatteryStatus::FAIR;
  } else {
    return BatteryStatus::BAD;
  }
}

byte BatteryStatus::ToByte(BatteryStatus status) {
  if (status.weight == BatteryStatus::GOOD.weight) {
    return 0;
  } else if (status.weight == BatteryStatus::FAIR.weight) {
    return 1;
  } else {
    return 2;
  }
}

byte ChargingState::ToByte(ChargingState state) { return state.id; }

ChargingState ChargingState::FromByte(byte data) {
  if (data == 0) {
    return CHARGED;
  } else if (data == 1) {
    return CHARGING;
  } else if (data == 2) {
    return IDLE;
  } else if (data == 3) {
    return DISCONNECTED;
  } else {
    return FAULT;
  }
}
} // namespace acid::hardware

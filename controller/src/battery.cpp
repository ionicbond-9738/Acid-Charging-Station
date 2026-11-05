// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "battery.h"
#include <Arduino.h>

namespace acid::hardware {

namespace {
// Battery module divider: 33k from the battery to the ADC node and 10k from
// the ADC node to ground. Vbattery = Vadc * (R_TOP + R_BOTTOM) / R_BOTTOM.
constexpr float R_TOP = 33.0f;
constexpr float R_BOTTOM = 10.0f;
constexpr float CUTOFF_VOLTAGE = 6.0f;
// Resting voltage of a fully charged 12 V lead-acid battery. Charging is
// stopped here and is not restarted until the battery falls below
// RECHARGE_VOLTAGE, which prevents surface charge from causing rapid
// charge/discharge cycling.
constexpr float CHARGED_VOLTAGE = 12.8f;
constexpr float RECHARGE_VOLTAGE = 12.4f;
constexpr float ADC_REFERENCE = 5.0f;
constexpr float ADC_MAX = 1023.0f;
} // namespace

Battery::Battery(BatteryID id, uint8_t pin, BatteryStatus status)
    : m_id(id), m_measurePin(pin), m_status(status) {
  // No pinMode() here: m_measurePin is an analog channel number (A0, A1,
  // ...), not a digital pin. analogRead() configures the input itself, and
  // calling pinMode(0/1, INPUT) would touch the hardware serial pins.
}

float Battery::GetLastVoltage() const { return m_lastVoltage; }

float Battery::Measure() {
  m_lastVoltage = analogRead(m_measurePin) * ADC_REFERENCE / ADC_MAX *
                  (R_TOP + R_BOTTOM) / R_BOTTOM;

  return m_lastVoltage;
}

uint8_t Battery::GetID() const { return m_id; }

uint8_t Battery::GetMeasurePin() const { return m_measurePin; }

float Battery::GetWeight() const { return m_status.weight * m_lastVoltage; }

bool Battery::IsCharged() const {
  return m_lastVoltage >= CHARGED_VOLTAGE;
}

bool Battery::NeedsRecharge() const {
  return m_lastVoltage <= RECHARGE_VOLTAGE;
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

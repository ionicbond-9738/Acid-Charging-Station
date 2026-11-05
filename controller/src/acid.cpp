// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"
#include "persistant.h"

namespace {
// How often the controller disconnects the charger to re-measure every
// battery and decide which battery should charge next.
constexpr unsigned long UPDATE_INTERVAL_MS = 30000UL;

// Value read from EEPROM that was never written. EEPROM.erase() fills it
// with 0xff.
constexpr uint8_t EEPROM_UNSET = 0xff;
} // namespace

acid::AcidRuntime::AcidRuntime(uint8_t chargerId)
    : m_charger{m_leds, chargerId} {}

void acid::AcidRuntime::Setup() {
  for (const auto &battery : m_charger.GetBatteries()) {
    // Load the saved battery quality from EEPROM. A blank cell must keep the
    // default from the battery definition instead of turning every new
    // battery into a BAD one.
    const uint8_t statusByte = data::LoadData(battery.GetID());

    if (statusByte != EEPROM_UNSET) {
      hardware::BatteryStatus status =
          hardware::BatteryStatus::FromByte(statusByte);
      m_charger.SetBatteryStatus(battery.GetID(), status);
    }
  }

  cereal::Begin();
  m_charger.Update();
  m_updateTimer.Reset();
}

bool acid::AcidRuntime::AddBattery(hardware::Battery battery,
                                   uint8_t relayPin) {
  return m_charger.AddBattery(battery, relayPin);
}

void acid::AcidRuntime::RelaySafety() {
  uint8_t activeRelayCount = 0;

  for (const hardware::Relay &relay : m_charger.GetRelays()) {
    activeRelayCount += relay.getState() ? 1 : 0;
  }

  // Failsafe: charging two batteries at once is never allowed.
  if (activeRelayCount > 1) {
    m_charger.DisableCharging();
  }
}

void acid::AcidRuntime::Loop() {
  RelaySafety();

  if (m_phase == Phase::Settling) {
    // Keep servicing serial traffic while the batteries recover. The
    // charger defers any force request until the measurement is complete.
    if (m_updateTimer.GetElapsedTime() >=
        hardware::Charger::SETTLE_TIME_MS) {
      m_charger.CompleteMeasurement();
      m_updateTimer.Reset();
      m_phase = Phase::Running;
    }
  } else if (m_updateTimer.GetElapsedTime() >= UPDATE_INTERVAL_MS) {
    m_charger.BeginMeasurement();
    m_updateTimer.Reset();
    m_phase = Phase::Settling;
  } else {
    m_charger.MeasureInactive();
  }

  auto message = cereal::Read();

  if (message.has_value()) {
    m_charger.HandleMessage(message.value());
  }
}

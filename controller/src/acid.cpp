// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"
#include "persistant.h"

namespace {
// How often the controller disconnects the charger to re-measure every
// battery and decide which battery should charge next.
constexpr unsigned long UPDATE_INTERVAL_MS = 30000UL;
} // namespace

acid::AcidRuntime::AcidRuntime(uint8_t chargerId)
    : m_charger{m_leds, chargerId} {}

void acid::AcidRuntime::Setup() {
  for (const auto &battery : m_charger.GetBatteries()) {
    // Load the saved battery quality from EEPROM.
    byte statusByte = data::LoadData(battery.GetID());
    hardware::BatteryStatus status =
        hardware::BatteryStatus::FromByte(statusByte);
    m_charger.SetBatteryStatus(battery.GetID(), status);
  }

  m_updateTimer.Reset();
  cereal::Begin();
  m_charger.Update();
}

void acid::AcidRuntime::AddBattery(hardware::Battery battery,
                                   uint8_t relayPin) {
  m_charger.AddBattery(battery, relayPin);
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

  if (m_updateTimer.GetElapsedTime() >= UPDATE_INTERVAL_MS) {
    m_charger.Update();
    m_updateTimer.Reset();
  }

  m_charger.MeasureInactive();

  auto message = cereal::Read();

  if (message.has_value()) {
    m_charger.HandleMessage(message.value());
  }
}

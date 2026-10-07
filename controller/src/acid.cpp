// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"
#include "persistant.h"

const unsigned long waitTime = 30000000000000L; // millis

acid::AcidRuntime::AcidRuntime(uint8_t chargerId)
    : m_charger{m_leds, chargerId} {}

void acid::AcidRuntime::Setup() {
  for (auto bat :
       m_charger.GetBatteries()) { // Load battery statusi from eeprom
    byte statusByte = data::LoadData(bat.GetID());
    hardware::BatteryStatus status =
        hardware::BatteryStatus::FromByte(statusByte);
    m_charger.SetBatteryStatus(bat.GetID(), status);
  }

  m_updateTimer.Reset();
  cereal::Begin();
  m_charger.UpdateCharged();

  for (auto bat : m_charger.GetBatteries()) {
    m_charger.SendData(bat, cereal::MessageType::SET_STATE);
  }
}

void acid::AcidRuntime::AddBattery(hardware::Battery battery,
                                   uint8_t relayPin) {
  m_charger.AddBattery(battery, relayPin);
}

void acid::AcidRuntime::RelaySaftey() {
  uint8_t activeRelayCount = 0;
  for (const hardware::Relay &r : m_charger.GetRelays()) {
    activeRelayCount += r.getState() ? 1 : 0;
  }

  if (activeRelayCount >
      1) { // failsafe for if two batteries are charging at the same time, not
    // sure this works or if necessary
    m_charger.DisableCharging();
    return;
  }
}

void acid::AcidRuntime::Loop() {
  RelaySaftey();

  if (m_updateTimer.GetElapsedTime() >= waitTime) {
    m_updateChargingFlag = true;
  }

  m_charger.MeasureInactive();

  auto msg = cereal::Read();

  if (msg.has_value()) {
    m_charger.HandleMessage(msg.value());
  }

  if (m_updateChargingFlag) {
    m_charger.DisableCharging();
    m_charger.Update();

    m_updateChargingFlag = false;
    m_updateTimer.Reset();
  }
}

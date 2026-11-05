// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "charger.h"

#include "cereal.h"
#include "elapsed.h"
#include "persistant.h"

#include <Arduino.h>

namespace acid::hardware {

namespace {
// Time to let battery voltages recover after the relays are opened.
constexpr uint32_t SETTLE_TIME_MS = 3000;

// How often non-charging batteries are refreshed for the dashboard.
constexpr uint32_t MEASURE_INTERVAL_MS = 4000;
} // namespace

Charger::Charger(LedStrip &ledStrip, uint8_t chargerId)
    : m_ledStrip(ledStrip), m_chargerId(chargerId) {}

BatteryID Charger::GetActiveId() const { return m_activeId; }

void Charger::AddBattery(Battery battery, uint8_t relayPin) {
  if (m_batteries.full() || m_relays.full() ||
      DoesBatteryExist(battery.GetID())) {
    return;
  }

  // Keep the relay vector in sync with the battery vector. Relay IDs are not
  // used as vector indexes because battery IDs do not have to start at zero.
  m_batteries.push_back(battery);
  m_relays.push_back(Relay{relayPin});
}

void Charger::SetBatteryStatus(BatteryID batteryId, BatteryStatus status) {
  Battery *battery = FindBattery(batteryId);

  if (battery != nullptr) {
    battery->SetStatus(status);
  }
}

void Charger::Charge(BatteryID id) {
  if (id == INVALID_BATTERY_ID) {
    DisableCharging();
    return;
  }

  Battery *battery = FindBattery(id);

  if (battery == nullptr) {
    return;
  }

  // Never energize a relay for an empty slot.
  if (battery->IsDisconnected()) {
    return;
  }

  // Already charging this battery.
  if (m_activeId == id) {
    return;
  }

  // Stop the current battery before starting another one. This guarantees
  // that two relays are never closed at the same time.
  DisableCharging();

  Relay *relay = FindRelay(id);

  if (relay == nullptr) {
    return;
  }

  m_activeId = id;
  relay->Set(true);
  battery->SetChargingState(ChargingState::CHARGING);
}

void Charger::ForceCharge(BatteryID id) {
  Battery *battery = FindBattery(id);

  if (battery == nullptr || battery->IsDisconnected()) {
    return;
  }

  // Keep this battery selected until it is fully charged or disconnected,
  // even if another battery would normally have a higher priority.
  m_forcedId = id;
  Charge(id);
}

void Charger::DisableCharging() {
  for (Relay &relay : m_relays) {
    relay.Set(false);
  }

  // No relay is closed anymore, so no battery may report CHARGING. CHARGED
  // and DISCONNECTED states are still valid.
  for (Battery &battery : m_batteries) {
    if (battery.GetChargingState().id == ChargingState::CHARGING.id) {
      battery.SetChargingState(ChargingState::IDLE);
    }
  }

  m_activeId = INVALID_BATTERY_ID;
}

void Charger::Update() {
  if (m_batteries.empty()) {
    return;
  }

  const BatteryID forcedId = m_forcedId;

  // Open every relay and wait for the battery voltages to settle. Measuring
  // while a battery is connected to the charger gives the charger voltage,
  // not the battery voltage.
  DisableCharging();
  delay(SETTLE_TIME_MS);

  MeasureAll();
  RefreshChargingStates();

  // A manually selected battery keeps priority until it is charged or
  // disconnected. Do not pick a different battery in the meantime.
  if (forcedId != INVALID_BATTERY_ID) {
    Battery *forced = FindBattery(forcedId);

    if (forced != nullptr &&
        forced->GetChargingState().id == ChargingState::IDLE.id) {
      Charge(forcedId);
      SetLeds();
      BroadcastStates();
      return;
    }

    // The forced battery is done (or gone), so resume automatic selection.
    m_forcedId = INVALID_BATTERY_ID;
  }

  Battery *next = FindBatteryToCharge();

  if (next != nullptr) {
    Charge(next->GetID());
  }

  SetLeds();
  BroadcastStates();
}

void Charger::MeasureInactive() {
  static time::ElapsedTime timer{};

  if (!timer.ResetIfElapsed(MEASURE_INTERVAL_MS)) {
    return;
  }

  for (Battery &battery : m_batteries) {
    // Never measure the active battery: its relay is closed, so the ADC
    // would read the charger output instead of the battery.
    if (battery.GetID() == m_activeId) {
      continue;
    }

    battery.Measure();

    if (battery.IsDisconnected()) {
      battery.SetChargingState(ChargingState::DISCONNECTED);
    } else if (battery.IsCharged()) {
      battery.SetChargingState(ChargingState::CHARGED);
    } else {
      battery.SetChargingState(ChargingState::IDLE);
    }

    SendData(battery, cereal::MessageType::SET_VOLTAGE);
  }

  SetLeds();
}

void Charger::HandleMessage(const cereal::Message &data) {
  if (data.chargerId != m_chargerId || !DoesBatteryExist(data.batteryId)) {
    return;
  }

  switch (data.type) {
    case cereal::MessageType::SET_VOLTAGE:
      // Voltage is always measured on the controller.
      break;

    case cereal::MessageType::SET_STATE:
      if (data.state.id == ChargingState::CHARGING.id) {
        ForceCharge(data.batteryId);
      } else {
        if (m_forcedId == data.batteryId) {
          m_forcedId = INVALID_BATTERY_ID;
        }

        if (m_activeId == data.batteryId) {
          DisableCharging();
        }
      }
      break;

    case cereal::MessageType::SET_STATUS:
      SetBatteryStatus(data.batteryId, data.status);

      acid::data::SaveData(
          data.batteryId,
          BatteryStatus::ToByte(data.status));
      break;
  }

  SetLeds();
  BroadcastStates();
}

void Charger::SendData(
    const Battery &battery,
    cereal::MessageType msgType) {

  cereal::Message message{
      .type = msgType,
      .chargerId = m_chargerId,
      .batteryId = battery.GetID(),
      .voltage = battery.GetLastVoltage(),
      .status = battery.GetStatus(),
      .state = battery.GetChargingState()
  };

  cereal::Send(message);
}

bool Charger::DoesBatteryExist(BatteryID id) const {
  for (const Battery &battery : m_batteries) {
    if (battery.GetID() == id) {
      return true;
    }
  }

  return false;
}

etl::optional<Battery *> Charger::GetBattery(BatteryID id) {
  Battery *battery = FindBattery(id);

  if (battery == nullptr) {
    return {};
  }

  return battery;
}

uint8_t Charger::GetChargerId() const { return m_chargerId; }

const etl::vector<Relay, MAX_VECTOR_SIZE> &
Charger::GetRelays() const {
  return m_relays;
}

const etl::vector<Battery, MAX_VECTOR_SIZE> &
Charger::GetBatteries() const {
  return m_batteries;
}

Battery *Charger::FindBattery(BatteryID id) {
  for (Battery &battery : m_batteries) {
    if (battery.GetID() == id) {
      return &battery;
    }
  }

  return nullptr;
}

Relay *Charger::FindRelay(BatteryID id) {
  for (size_t i = 0; i < m_batteries.size() && i < m_relays.size(); ++i) {
    if (m_batteries[i].GetID() == id) {
      return &m_relays[i];
    }
  }

  return nullptr;
}

Battery *Charger::FindBatteryToCharge() {
  Battery *best = nullptr;

  for (Battery &battery : m_batteries) {
    // Only fully connected, not-yet-charged batteries are candidates.
    if (battery.GetChargingState().id != ChargingState::IDLE.id) {
      continue;
    }

    if (best == nullptr || battery.GetWeight() > best->GetWeight()) {
      best = &battery;
    }
  }

  return best;
}

void Charger::MeasureAll() {
  for (Battery &battery : m_batteries) {
    battery.Measure();
  }
}

void Charger::RefreshChargingStates() {
  for (Battery &battery : m_batteries) {
    if (battery.IsDisconnected()) {
      battery.SetChargingState(ChargingState::DISCONNECTED);
    } else if (battery.IsCharged()) {
      battery.SetChargingState(ChargingState::CHARGED);
    } else {
      battery.SetChargingState(ChargingState::IDLE);
    }
  }
}

void Charger::SetLeds() {
  for (Battery &battery : m_batteries) {
    m_ledStrip.SetLedStatus(
        battery.GetID(),
        battery.GetChargingState().color);
  }
}

void Charger::BroadcastStates() {
  for (Battery &battery : m_batteries) {
    SendData(battery, cereal::MessageType::SET_STATE);
  }
}

} // namespace acid::hardware

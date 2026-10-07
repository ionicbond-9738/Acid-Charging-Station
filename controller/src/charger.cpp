// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "charger.h"
#include "cereal.h"
#include "elapsed.h"
#include "persistant.h"

namespace acid::hardware {
Charger::Charger(LedStrip ledStrip, uint8_t chargerId)
    : m_ledStrip(ledStrip), m_chargerId(chargerId) {}

BatteryID Charger::GetActiveId() { return m_activeId; }

void Charger::Charge(BatteryID id) {
  if (id != INVALID_BATTERY_ID) {
    if (m_activeId != INVALID_BATTERY_ID) {
      auto old = GetBattery(m_activeId);
      if (!old.has_value())
        return;

      old.value()->SetChargingState(ChargingState::IDLE);
    }

    auto battery = GetBattery(id);
    if (!battery.has_value())
      return;

    DisableCharging();

    m_activeId = id;
    m_relays[id].Set(true);

    battery.value()->SetChargingState(ChargingState::CHARGING);
  }
}

void Charger::AddBattery(Battery battery, uint8_t relayPin) {
  m_batteries.push_back(battery);
  m_relays.push_back(Relay{relayPin});
}

void Charger::SetBatteryStatus(BatteryID batteryId, BatteryStatus status) {
  auto bat = GetBattery(batteryId);
  if (bat.has_value()) {
    bat.value()->SetStatus(status);
  }
}

void Charger::DisableCharging() {
  for (Relay &r : m_relays) {
    r.Set(false);
  }
  m_activeId = INVALID_BATTERY_ID;
}

void Charger::MeasureAll() {
  for (Battery &r : m_batteries) {
    r.Measure();
  }
}

Battery Charger::ChargeClosest() {
  Battery toCharge = m_batteries.at(0);
  for (Battery &battery : m_batteries) {
    if (battery.GetWeight() > toCharge.GetWeight() && !battery.IsCharged()) {
      toCharge = battery;
    }
  }
  return toCharge;
}

Battery Charger::ChargeFarthest() // not currently in use
{
  Battery toCharge = m_batteries.at(0);
  for (const Battery &battery : m_batteries) {
    if (battery.GetWeight() < toCharge.GetWeight() && battery.GetWeight() > 0) {
      toCharge = battery;
    }
  }
  return toCharge;
}

void Charger::UpdateCharged() {
  DisableCharging();

  delay(1000);

  MeasureAll();
  Battery toCharge = m_batteries.at(0);
  bool allCharged = true;

  for (Battery &battery : m_batteries) {
    if (battery.GetWeight() >= 0 && !battery.IsCharged()) {
      allCharged = false;
    }
  }

  SetAllChargingStates();

  toCharge = ChargeClosest();

  if (toCharge.GetWeight() <= 0 || allCharged) {
    DisableCharging();
    return;
    // don't charge if all are charged all none are connected
  }

  Charge(toCharge.GetID());

  for (auto &battery : m_batteries) {
    SendData(battery, cereal::MessageType::SET_STATE);
  }
}

void Charger::Update() {
  auto prev = GetBattery(m_activeId);

  if (!prev.has_value())
    UpdateCharged();
  else if (prev.value()->IsCharged() || prev.value()->GetChargingState().id ==
                                            ChargingState::DISCONNECTED.id) {
    UpdateCharged();
  }

  SetLeds();
  if (prev.has_value()) {
    SendData(*prev.value(), cereal::MessageType::SET_STATE);
  }
  auto newBattery = GetBattery(m_activeId);

  if (newBattery.has_value()) {
    SendData(
        *newBattery.value(),
        cereal::MessageType::SET_STATE); // send data for the currently charging
                                         // battery as well as for the previous
                                         // battery incase of switch.
  }
}

void Charger::HandleMessage(const cereal::Message &data) {
  if (data.chargerId != m_chargerId)
    return;

  if (DoesBatteryExist(data.batteryId)) {
    switch (data.type) {
    case cereal::MessageType::SET_VOLTAGE:
      break;
    case cereal::MessageType::SET_STATE:
      if (data.state.id == ChargingState::CHARGING.id) {
        Charge(data.batteryId);
      }
      break;
    case cereal::MessageType::SET_STATUS:
      SetBatteryStatus(data.batteryId, data.status);
      acid::data::SaveData(data.batteryId, BatteryStatus::ToByte(data.status));

      break;
    }

    for (auto &battery : m_batteries) {
      SendData(battery, cereal::MessageType::SET_STATE);
    }
  }
}

void Charger::SendData(Battery battery, cereal::MessageType msgType) {
  cereal::Message msg{.type = msgType,
                      .chargerId = m_chargerId,
                      .batteryId = battery.GetID(),
                      .voltage = battery.GetLastVoltage(),
                      .status = battery.GetStatus(),
                      .state = battery.GetChargingState()};

  cereal::Send(msg);
}

bool Charger::DoesBatteryExist(BatteryID id) {
  for (Battery &battery : m_batteries) {
    if (battery.GetID() == id) {
      return true;
    }
  };
  return false;
}

etl::optional<Battery *> Charger::GetBattery(BatteryID id) {
  for (auto &bat : m_batteries) {
    if (bat.GetID() == id) {
      return &bat;
    }
  }

  return {};
}

const uint8_t Charger::GetChargerId() const { return m_chargerId; }

const etl::vector<Relay, MAX_VECTOR_SIZE> &Charger::GetRelays() const {
  return m_relays;
}

const etl::vector<Battery, MAX_VECTOR_SIZE> &Charger::GetBatteries() const {
  return m_batteries;
}

void Charger::MeasureInactive() {
  static time::ElapsedTime timer{};

  if (timer.ResetIfElapsed(4000L)) // 4 seconds
  {
    for (Battery &battery : m_batteries) {
      if (battery.GetID() != m_activeId) {
        battery.Measure();
      }

      SendData(battery, cereal::MessageType::SET_VOLTAGE);
    }
  }
}

void Charger::SetAllChargingStates() {
  for (Battery &battery : m_batteries) {
    if (battery.GetLastVoltage() <= 6) {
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
    m_ledStrip.SetLedStatus(battery.GetID(), battery.GetChargingState().color);
  }
}
} // namespace acid::hardware

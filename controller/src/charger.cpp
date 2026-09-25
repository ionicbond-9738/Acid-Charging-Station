// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "charger.h"
#include "cereal.h"
#include <vector>

namespace acid::hardware {
Charger::Charger(LedStrip ledStrip, uint8_t chargerId)
    : m_ledStrip(ledStrip), m_chargerId(chargerId) {}

BatteryID Charger::GetActiveId() { return m_activeId; }

void Charger::Charge(BatteryID id) {
  DisableCharging();
  if (id != INVALID_BATTERY_ID) {
    m_activeId = id;
    m_relays.at(id).Set(true);
  }
}

void Charger::AddBattery(Battery battery, uint8_t relayPin) {
  m_batteries.push_back(battery);
  m_relays.push_back(Relay{relayPin});
}

void Charger::SetBatteryStatus(BatteryID batteryId, BatteryStatus status) {
  m_batteries.at(batteryId).SetStatus(status);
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
  delay(3000);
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

  toCharge.SetChargingState(ChargingState::CHARGING);
  Charge(toCharge.GetID());
}

void Charger::Update() {
  BatteryID lastId = m_activeId;
  if (m_batteries.at(m_activeId).IsCharged()) {
    UpdateCharged();
  }
  if (lastId == m_activeId) {
    Charge(m_activeId);
  }
  SetLeds();
  SendData(m_batteries.at(lastId));
  SendData(m_batteries.at(m_activeId)); //send data for the currently charging battery as well as for the previous battery incase of switch.
}

void Charger::InterpretMessage(std::vector<byte> data) {
  if (data.at(1) == m_chargerId && DoesBatteryExist(data.at(3))) {
    switch (data.at(0)) {
    case 1:
      return;
    case 2: // setCharging
      Charge(data.at(3));
      break;
    case 3: // setStatus
      SetBatteryStatus(data.at(3), BatteryStatus::ConvertBatteryStatusFromByte(data.at(5)));
      break;
    }
  }
}

void Charger::SendData(Battery battery) {
    byte data[] = {1,
                   m_chargerId,
                   battery.GetID(),
                   static_cast<byte>(battery.GetLastVoltage()),
                   static_cast<byte>(battery.GetLastVoltage() * 100) % 100,
                   BatteryStatus::ConvertBatteryStatusFromStatus(battery.GetStatus()),
                   ChargingState::ConvertChargingStateFromState(battery.GetChargingState())};
    cereal::Send(data);
}

bool Charger::DoesBatteryExist(BatteryID id) {
  for (Battery &battery : m_batteries) {
    if (battery.GetID() == id) {
      return true;
    }
  };
  return false;
}

const uint8_t Charger::GetChargerId() const { return m_chargerId; }

const std::vector<Relay> &Charger::GetRelays() const { return m_relays; }

const std::vector<Battery> &Charger::GetBatteries() const {
  return m_batteries;
}

void Charger::MeasureInactive() {
  for (Battery &battery : m_batteries) {
    if (battery.GetID() != m_activeId) {
      battery.Measure();
    }
  }
}

void Charger::SetAllChargingStates() {
  for (Battery &battery : m_batteries) {
    if (battery.GetWeight() <= 0) {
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

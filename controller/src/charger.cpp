// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "charger.h"
#include <vector>

namespace acid::hardware
{
  Charger::Charger(LedStrip ledStrip) : m_ledStrip(ledStrip) {}

  BatteryID_t Charger::GetActiveId() { return m_activeId; }

  void Charger::Charge(BatteryID_t id)
  {
    DisableCharging();
    if (id != INVALID_BATTERY_ID)
    {
      m_activeId = id;
      m_relays.at(id).Set(true);
    }
  }

  void Charger::AddBattery(Battery battery, uint8_t relayPin)
  {
    m_batteries.push_back(battery);
    m_relays.push_back(Relay{relayPin});
  }

  void Charger::DisableCharging()
  {
    for (Relay &r : m_relays)
    {
      r.Set(false);
    }
    m_activeId = INVALID_BATTERY_ID;
  }

  void Charger::MeasureAll()
  {
    for (Battery &r : m_batteries)
    {
      r.Measure();
    }
  }

  Battery Charger::ChargeClosest()
  {
    Battery toCharge = m_batteries.at(0);
    for (Battery &battery : m_batteries)
    {
      if (battery.GetWeight() > toCharge.GetWeight() && !battery.IsCharged())
      {
        toCharge = battery;
      }
    }
    return toCharge;
  }

  Battery Charger::ChargeFarthest() // not currently in use
  {
    Battery toCharge = m_batteries.at(0);
    for (const Battery &battery : m_batteries)
    {
      if (battery.GetWeight() < toCharge.GetWeight() && battery.GetWeight() > 0)
      {
        toCharge = battery;
      }
    }
    return toCharge;
  }

  void Charger::UpdateCharged()
  {
    DisableCharging();
    delay(3000);
    MeasureAll();
    Battery toCharge = m_batteries.at(0);
    bool allCharged = true;

    for (Battery &battery : m_batteries)
    {
      if (battery.GetWeight() >= 0 && !battery.IsCharged())
      {
        allCharged = false;
      }
    }

    SetAllChargingStates();

    toCharge = ChargeClosest();

    if (toCharge.GetWeight() <= 0 || allCharged)
    {
      DisableCharging();
      return;
      // don't charge if all are charged all none are connected
    }

    toCharge.SetChargingState(ChargingState::CHARGING);
    Charge(toCharge.GetID());
  }

  void Charger::Update()
  {
    BatteryID_t lastId = m_activeId;
    if (m_batteries.at(m_activeId).IsCharged())
    {
      UpdateCharged();
    }
    if (lastId == m_activeId)
    {
      Charge(m_activeId);
    }
    SetLeds();
  }

  const std::vector<Relay> &Charger::GetRelays() const { return m_relays; }

  const std::vector<Battery> &Charger::GetBatteries() const
  {
    return m_batteries;
  }

  void Charger::MeasureInactive()
  {
    for (Battery &battery : m_batteries)
    {
      if (battery.GetID() != m_activeId)
      {
        battery.Measure();
      }
    }
  }

  void Charger::SetAllChargingStates()
  {
    for (Battery &battery : m_batteries)
    {
      if (battery.GetWeight() <= 0)
      {
        battery.SetChargingState(ChargingState::DISCONNECTED);
      }
      else if (battery.IsCharged())
      {
        battery.SetChargingState(ChargingState::CHARGED);
      }
      else
      {
        battery.SetChargingState(ChargingState::IDLE);
      }
    }
  }

  void Charger::SetLeds()
  {
    for (Battery &battery : m_batteries)
    {
      m_ledStrip.SetLedStatus(battery.GetID(), battery.GetChargingState().color);
    }
  }
} // namespace acid::hardware

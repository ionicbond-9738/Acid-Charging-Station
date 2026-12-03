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
// How often non-charging batteries are refreshed for the dashboard.
constexpr uint32_t MEASURE_INTERVAL_MS = 4000;

// A state change has to be seen this many measurement cycles in a row before
// it is applied. One noisy reading must never stop or restart a charge.
constexpr uint8_t STATE_CONFIRMATIONS = 2;
} // namespace

Charger::Charger(LedStrip &ledStrip, uint8_t chargerId)
    : m_ledStrip(ledStrip), m_chargerId(chargerId) {}

BatteryID Charger::GetActiveId() const { return m_activeId; }

bool Charger::AddBattery(Battery battery, uint8_t relayPin) {
  if (m_batteries.full() || m_relays.full() ||
      DoesBatteryExist(battery.GetID()) || HasPinConflict(battery, relayPin)) {
    return false;
  }

  // Keep the relay vector in sync with the battery vector. Relay IDs are not
  // used as vector indexes because battery IDs do not have to start at zero.
  m_batteries.push_back(battery);
  m_relays.push_back(Relay{relayPin});
  return true;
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
  m_settleTimer.Reset();
}

void Charger::ForceCharge(BatteryID id) {
  Battery *battery = FindBattery(id);

  if (battery == nullptr || battery->IsDisconnected()) {
    return;
  }

  // A battery that is already full must not be charged again. This also
  // protects against a stale low-voltage reading from before the last
  // measurement cycle.
  if (battery->IsCharged() ||
      battery->GetChargingState().id == ChargingState::CHARGED.id) {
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
  m_settleTimer.Reset();
}

void Charger::Update() {
  BeginMeasurement();
  delay(SETTLE_TIME_MS);
  CompleteMeasurement();
}

void Charger::BeginMeasurement() {
  // Remember what was charging before the relays are opened. After the
  // measurement we continue with the same battery if it is still healthy.
  m_resumeId = m_activeId;
  m_measurementPending = true;
  DisableCharging();
}

void Charger::CompleteMeasurement() {
  m_measurementPending = false;

  if (m_batteries.empty()) {
    m_forcedId = INVALID_BATTERY_ID;
    m_pendingForceId = INVALID_BATTERY_ID;
    m_resumeId = INVALID_BATTERY_ID;
    return;
  }

  MeasureAll();
  RefreshChargingStates();

  bool forcedSelected = false;

  // A force request that arrived during the settle time is applied first,
  // now that the measurements are valid and the relays are under control.
  if (m_pendingForceId != INVALID_BATTERY_ID) {
    const BatteryID pendingId = m_pendingForceId;
    m_pendingForceId = INVALID_BATTERY_ID;
    ForceCharge(pendingId);
    forcedSelected = (m_activeId == pendingId);
  }

  // A manually selected battery keeps priority until it is charged or
  // disconnected. Do not pick a different battery in the meantime.
  if (!forcedSelected && m_forcedId != INVALID_BATTERY_ID) {
    Battery *forced = FindBattery(m_forcedId);

    if (forced != nullptr &&
        forced->GetChargingState().id == ChargingState::IDLE.id) {
      Charge(m_forcedId);
      forcedSelected = true;
    }

    // If the forced battery is charged or gone, resume automatic selection.
    if (!forcedSelected) {
      m_forcedId = INVALID_BATTERY_ID;
    }
  }

  // Continue with the battery that was already charging instead of rotating
  // to the next slot. This keeps one battery on the charger until it is full
  // or removed, even if a noisy reading briefly made another slot look better.
  if (!forcedSelected && m_resumeId != INVALID_BATTERY_ID) {
    Battery *resume = FindBattery(m_resumeId);

    if (resume != nullptr &&
        resume->GetChargingState().id == ChargingState::IDLE.id) {
      Charge(m_resumeId);
      forcedSelected = true;
    }
  }

  m_resumeId = INVALID_BATTERY_ID;

  if (!forcedSelected) {
    SelectBattery();
  }

  m_measureTimer.Reset();
  SetLeds();
  BroadcastStates();
}

void Charger::MeasureInactive() {
  if (m_batteries.empty()) {
    return;
  }

  // Measuring while another relay is closed couples charger current into the
  // ADC and makes the readings jump. The 30 s update measures every battery
  // with all relays open; between updates, only refresh when idle.
  if (m_activeId != INVALID_BATTERY_ID) {
    return;
  }

  // Do not measure a battery that was just disconnected. Its voltage is
  // still recovering and would read too high.
  if (m_settleTimer.GetElapsedTime() < SETTLE_TIME_MS) {
    return;
  }

  if (!m_measureTimer.ResetIfElapsed(MEASURE_INTERVAL_MS)) {
    return;
  }

  for (size_t i = 0; i < m_batteries.size(); ++i) {
    Battery &battery = m_batteries[i];

    // Never measure the active battery: its relay is closed, so the ADC
    // would read the charger output instead of the battery.
    if (battery.GetID() == m_activeId) {
      continue;
    }

    battery.Measure();
    ApplyChargingState(battery, i);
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
      if (m_measurementPending) {
        // Anything that closes a relay has to wait until the measurement is
        // finished. Remember force requests so they are not lost.
        if (data.state.id == ChargingState::CHARGING.id) {
          m_pendingForceId = data.batteryId;
        }
        return;
      }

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

  // Do not broadcast the temporary IDLE states that exist while the relays
  // are open for a measurement. CompleteMeasurement() reports the final
  // states, so the dashboard never sees a charge session stop and restart.
  if (!m_measurementPending) {
    SetLeds();
    BroadcastStates();
  }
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
  const size_t count = m_batteries.size();

  if (count == 0) {
    return nullptr;
  }

  // Round-robin through the eligible batteries. Selecting the highest
  // voltage every time can keep the charger busy with an almost-full battery
  // and starve the others indefinitely.
  for (size_t offset = 0; offset < count; ++offset) {
    const size_t index = (m_nextSelection + offset) % count;
    Battery &battery = m_batteries[index];

    // Only fully connected, not-yet-charged batteries are candidates.
    if (battery.GetChargingState().id == ChargingState::IDLE.id) {
      m_nextSelection = (index + 1) % count;
      return &battery;
    }
  }

  return nullptr;
}

bool Charger::HasPinConflict(
    const Battery &battery,
    uint8_t relayPin) const {
  const uint8_t ledPin = m_ledStrip.GetPin();
  const uint8_t measurePin = battery.GetMeasurePin();

  if (relayPin == ledPin || measurePin == ledPin ||
      relayPin == measurePin) {
    return true;
  }

  for (const Battery &existing : m_batteries) {
    if (existing.GetMeasurePin() == measurePin ||
        existing.GetMeasurePin() == relayPin) {
      return true;
    }
  }

  for (const Relay &relay : m_relays) {
    if (relay.GetPin() == relayPin || relay.GetPin() == measurePin) {
      return true;
    }
  }

  return false;
}

ChargingState Charger::DetermineChargingState(
    const Battery &battery, size_t index) {
  if (battery.IsDisconnected()) {
    // A removed battery must be reported at once so charging stops, and its
    // pending state-change confirmations are no longer meaningful.
    m_chargedCount[index] = 0;
    m_rechargeCount[index] = 0;
    return ChargingState::DISCONNECTED;
  }

  const bool chargedNow = battery.IsCharged();
  const bool rechargeNow = battery.NeedsRecharge();

  if (chargedNow) {
    if (m_chargedCount[index] < UINT8_MAX) {
      ++m_chargedCount[index];
    }
  } else {
    m_chargedCount[index] = 0;
  }

  if (rechargeNow) {
    if (m_rechargeCount[index] < UINT8_MAX) {
      ++m_rechargeCount[index];
    }
  } else {
    m_rechargeCount[index] = 0;
  }

  // Once charged, keep the CHARGED state until the battery has discharged
  // below the recharge threshold for several cycles. Without this hysteresis
  // the surface charge dropping after a full charge would immediately
  // restart charging.
  if (battery.GetChargingState().id == ChargingState::CHARGED.id) {
    if (m_rechargeCount[index] >= STATE_CONFIRMATIONS) {
      return ChargingState::IDLE;
    }

    return ChargingState::CHARGED;
  }

  if (m_chargedCount[index] >= STATE_CONFIRMATIONS) {
    return ChargingState::CHARGED;
  }

  return ChargingState::IDLE;
}

void Charger::ApplyChargingState(Battery &battery, size_t index) {
  battery.SetChargingState(DetermineChargingState(battery, index));
}

void Charger::MeasureAll() {
  for (Battery &battery : m_batteries) {
    battery.Measure();
  }
}

void Charger::RefreshChargingStates() {
  for (size_t i = 0; i < m_batteries.size(); ++i) {
    ApplyChargingState(m_batteries[i], i);
  }
}

void Charger::SelectBattery() {
  Battery *next = FindBatteryToCharge();

  if (next != nullptr) {
    Charge(next->GetID());
  }
}

void Charger::SetLeds() {
  // A battery's ID is not its position on the strip. The bench build uses
  // IDs 7-10, but there is still only one group of pixels per installed
  // battery. Addressing by the vector index keeps every build's LEDs inside
  // the strip instead of sending the bench IDs to pixels 30-49, which are
  // past the end of a four-slot strip and are silently dropped.
  for (size_t i = 0; i < m_batteries.size(); ++i) {
    m_ledStrip.SetLedStatus(
        static_cast<uint8_t>(i),
        m_batteries[i].GetChargingState().color);
  }

  // Clear groups that have no battery in this build so a colour from a
  // previous configuration cannot linger there.
  for (size_t i = m_batteries.size(); i < m_ledStrip.GetSlotCount(); ++i) {
    m_ledStrip.SetLedStatus(static_cast<uint8_t>(i), 0);
  }

  // Push the whole strip once, after every slot has been updated.
  m_ledStrip.Show();
}

void Charger::BroadcastStates() {
  for (Battery &battery : m_batteries) {
    SendData(battery, cereal::MessageType::SET_STATE);
  }
}

} // namespace acid::hardware

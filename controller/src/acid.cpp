// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"

const unsigned long waitTime = 30000L; // millis

acid::AcidRuntime::AcidRuntime() : m_charger{m_leds} {}

void acid::AcidRuntime::Setup() { m_updateTimer.Reset(); }

void acid::AcidRuntime::HandleMessage(cereal::generated::DataProto data) {
  if (data.type ==
      cereal::generated::MessageTypeProto::
          acid_cereal_generated_ProtoMessageTypeProto_CHOOSE_BATTERY_MESSAGE) {
    m_charger.Charge(data.payload.choose_battery.battery_id);
  } else if (
      data.type ==
      cereal::generated::MessageTypeProto::
          acid_cereal_generated_ProtoMessageTypeProto_SET_BATTERY_STATUS) {
    m_charger.SetBatteryStatus(
        data.payload.set_status.battery_id,
        {0}); // TODO: conversion between proto status to code status
    m_updateChargingFlag =
        true; // Should re-evaluate charging battery after its status changed
  }
}

void acid::AcidRuntime::AddBattery(hardware::Battery battery,
                                   uint8_t relayPin) {
  m_charger.AddBattery(battery, relayPin);
}

void acid::AcidRuntime::Loop() {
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

  if (m_updateTimer.GetElapsedTime() >= waitTime) {
    m_updateChargingFlag = true;
  }

  m_charger.MeasureInactive();

  if (m_updateChargingFlag) {
    m_charger.DisableCharging();
    m_charger.Update();

    m_updateChargingFlag = false;
    m_updateTimer.Reset();
  }
}

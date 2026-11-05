// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "relay.h"
#include <Arduino.h>

acid::hardware::Relay::Relay(uint8_t dataPin)
    : m_dataPin(dataPin), m_active(false) {
  pinMode(m_dataPin, OUTPUT);
  digitalWrite(m_dataPin, LOW);
}

void acid::hardware::Relay::Set(bool active) {
  m_active = active;
  digitalWrite(m_dataPin, active ? HIGH : LOW);
}

bool acid::hardware::Relay::getState() const { return m_active; }

uint8_t acid::hardware::Relay::GetPin() const { return m_dataPin; }

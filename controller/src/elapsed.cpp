// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "elapsed.h"
#include <Arduino.h>

acid::time::ElapsedTime::ElapsedTime() { Reset(); }

void acid::time::ElapsedTime::Reset() { m_startTime = millis(); }

unsigned long acid::time::ElapsedTime::GetElapsedTime() const {
  return millis() - m_startTime;
}

bool acid::time::ElapsedTime::ResetIfElapsed(unsigned long milliseconds) {
  bool hasElapsed = GetElapsedTime() >= milliseconds;

  if (hasElapsed) {
    Reset();
  }

  return hasElapsed;
}

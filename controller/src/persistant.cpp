// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "persistant.h"
#include <EEPROM.h>

void acid::data::SaveData(uint8_t addr, uint8_t data) {
  EEPROM.update(addr, data);
}

uint8_t acid::data::LoadData(uint8_t addr) { return EEPROM.read(addr); }

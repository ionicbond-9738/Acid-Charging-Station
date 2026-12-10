// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"

using namespace acid::hardware;

#define CHARGER_ID 0

acid::AcidRuntime runtime{CHARGER_ID};

void setup()
{
  acid::cereal::Begin();

#if CHARGER_ID == 0
  runtime.AddBattery(Battery{10, 3, BatteryStatus::FAIR}, 10);
  runtime.AddBattery(Battery{9, 1, BatteryStatus::FAIR}, 12);
  runtime.AddBattery(Battery{8, 2, BatteryStatus::FAIR}, 11);
  runtime.AddBattery(Battery{7, 0, BatteryStatus::GOOD}, 13);
#elif CHARGER_ID == 1
  runtime.AddBattery(Battery{1, 0, BatteryStatus::FAIR}, 13);
  runtime.AddBattery(Battery{2, 1, BatteryStatus::FAIR}, 11);
  runtime.AddBattery(Battery{3, 2, BatteryStatus::FAIR}, 12);
#elif CHARGER_ID == 2
  runtime.AddBattery(Battery{4, 0, BatteryStatus::FAIR}, 12);
  runtime.AddBattery(Battery{5, 2, BatteryStatus::FAIR}, 13);
  runtime.AddBattery(Battery{6, 1, BatteryStatus::FAIR}, 11);
#endif 

  runtime.Setup();
}

void loop() { runtime.Loop(); }

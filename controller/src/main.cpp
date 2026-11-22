// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "acid.h"
using namespace acid::hardware;

acid::AcidRuntime runtime{1};

void setup() {
  acid::cereal::Begin();

#if 0
  runtime.AddBattery(Battery{10, 3, BatteryStatus::FAIR}, 10);
  runtime.AddBattery(Battery{9, 1, BatteryStatus::FAIR}, 12);
  runtime.AddBattery(Battery{8, 2, BatteryStatus::FAIR}, 11);
  runtime.AddBattery(Battery{7,0, BatteryStatus::GOOD}, 13);
#elif 1
  runtime.AddBattery(Battery{1, 0, BatteryStatus::FAIR}, 13);
  runtime.AddBattery(Battery{2, 1, BatteryStatus::FAIR}, 11);
  runtime.AddBattery(Battery{3, 2, BatteryStatus::FAIR}, 12);
#endif

  runtime.Setup();
}

void loop() { runtime.Loop(); }

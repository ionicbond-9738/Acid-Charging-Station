// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "charger.h"
#include "elapsed.h"
#include "led.h"
#include "cereal.h"
#include "acid.h"
#include <Arduino.h>

using namespace acid::hardware;

acid::AcidRuntime runtime{};

void setup()
{
  acid::cereal::Begin();
  runtime.Setup();

#if 1
  runtime.AddBattery(Battery{3, 3, BatteryStatus::FAIR}, 2);
  runtime.AddBattery(Battery{4, 4, BatteryStatus::FAIR}, 3);
  runtime.AddBattery(Battery{5, 5, BatteryStatus::FAIR}, 5);
#endif
}

void loop()
{
  runtime.HandleMessage(acid::cereal::Read());
  runtime.Loop();
}

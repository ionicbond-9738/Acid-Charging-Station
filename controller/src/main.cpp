#include <Arduino.h>
#include "charger.h"
#include "elapsed.h"
#include "led.h"

using namespace acid;
using namespace acid::hardware;

#define PIXELSPERBATTERY 5
#define BATTERYCOUNT 10
#define LEDPIN 13

const unsigned long waitTime = 30000l; // millis

Charger charger{};
time::ElapsedTime m_updateTimer{};
Led led{charger, LEDPIN , PIXELSPERBATTERY , BATTERYCOUNT};

void setup()
{
#if 1
  charger.AddBattery(Battery{3, 3, BatteryStatus::FAIR}, 2);
  charger.AddBattery(Battery{4, 4, BatteryStatus::FAIR}, 3);
  charger.AddBattery(Battery{5, 5, BatteryStatus::FAIR}, 5);
#endif
  m_updateTimer.Reset();
}

void loop()
{
  uint8_t activeRelayCount = 0;
  for (const Relay &r : charger.GetRelays())
  {
    activeRelayCount += r.getState() ? 1 : 0;
  }
  if (activeRelayCount > 1)
  { // failsafe for if two batteries are charging at the same time, not sure this works or if necessary
    charger.DisableCharging();
    return;
  }

  charger.MeasureInactive();

  if (m_updateTimer.ResetIfElapsed(waitTime))
  {
    charger.DisableCharging();
    charger.Update();
    led.SetAllLeds();
  }
}

#include <Arduino.h>
#include "relay.h"
#include "charger.h"
#include "elapsed.h"

using namespace acid;
using namespace acid::hardware;

const unsigned long waitTime = 30000l; // millis

Charger charger{};
time::ElapsedTime m_updateTimer{};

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
  for (auto r : charger.GetRelays())
  {
    activeRelayCount += r.getState() ? 1 : 0;
  }
  if (activeRelayCount > 1)
  {
    charger.DisableCharging();
    return;
  }
  // failsafe for if two batteries are charging at the same time, not sure this works or if necessary

  charger.MeasureInactive();

  if (m_updateTimer.ResetIfElapsed(waitTime))
  {
    charger.DisableCharging();
    charger.Update();
  }
}

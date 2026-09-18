#include <Arduino.h>
#include "relay.h"
#include "charger.h"

using namespace acid::hardware;

const long waitTime = 120000;

Charger charger{};
unsigned long startTime;

void setup()
{
#if 1
  charger.AddBattery(Battery{3, 3, FAIR}, 2);
  charger.AddBattery(Battery{4, 4, FAIR}, 3);
  charger.AddBattery(Battery{5, 5, FAIR}, 5);
#endif
  startTime = millis();
}

void loop()
{
  unsigned long CurrentTime = millis();
  unsigned long ElapsedTime = CurrentTime - startTime;

  if (ElapsedTime >= waitTime)
  {
    charger.DisableCharging();
    charger.Update();
    startTime = millis();
  }
}

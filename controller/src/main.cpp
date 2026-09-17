#include <Arduino.h>
#include "relay.h"
#include "charger.h"
using namespace acid::hardware;

#define waitTime 120
Charger charger{};
unsigned long startTime;
void setup()
{

#if 1
  charger.AddBattery(Battery{3, 3}, 2);
  charger.AddBattery(Battery{4, 4}, 3);
  charger.AddBattery(Battery{5, 5}, 5);
#endif
  startTime = millis();
}

void loop()
{
  unsigned long CurrentTime = millis();
  unsigned long ElapsedTime = CurrentTime - startTime;

  if (ElapsedTime >= 120000)
  {
    charger.DisableCharging();
    charger.Update();
    startTime = millis();
  }
}

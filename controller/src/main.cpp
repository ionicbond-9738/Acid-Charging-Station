#include <Arduino.h>
#include "relay.h"
using namespace acid;

hardware::Relay relay1{2};

void setup()
{
  relay1.Set(false);
}

void loop()
{
  // put your main code here, to run repeatedly:
}

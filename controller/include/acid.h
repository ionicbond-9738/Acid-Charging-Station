#pragma once

#include "cereal.h"
#include "charger.h"
#include "elapsed.h"

#define PIXELSPERBATTERY 5
#define BATTERYCOUNT 10
#define LEDPIN 13

namespace acid
{
    class AcidRuntime
    {
    public:
        AcidRuntime(uint8_t chargerId);

    public:
        void Setup();
        void AddBattery(hardware::Battery battery, uint8_t relayPin);
        void Loop();

    private:
        void RelaySaftey();

    private:
        hardware::Charger m_charger;
        hardware::LedStrip m_leds{LEDPIN, PIXELSPERBATTERY, BATTERYCOUNT};
        time::ElapsedTime m_updateTimer{};

        bool m_updateChargingFlag = false; // Allows forcing of updating charging battery
    };
}

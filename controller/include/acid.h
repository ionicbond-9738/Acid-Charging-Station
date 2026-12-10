#pragma once

#include "cereal.h"
#include "charger.h"
#include "elapsed.h"

#define PIXELSPERBATTERY 6
#define BATTERYCOUNT 10
#define LEDPIN 9
 namespace acid
{
    class AcidRuntime
    {
    public:
        AcidRuntime(uint8_t chargerId);

    public:
        void Setup();
        bool AddBattery(hardware::Battery battery, uint8_t relayPin);
        void Loop();

    private:
        void RelaySafety();

    private:
        enum class Phase
        {
            Running,
            Settling,
        };

        // The LED strip must be constructed before the charger because the
        // charger keeps a reference to it.
        hardware::LedStrip m_leds{LEDPIN, PIXELSPERBATTERY, BATTERYCOUNT};
        hardware::Charger m_charger;
        time::ElapsedTime m_updateTimer{};
        Phase m_phase{Phase::Running};
    };
}

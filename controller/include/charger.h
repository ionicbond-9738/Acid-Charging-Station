#pragma once

#include <ArduinoSTL.h>
#include <vector>
#include "relay.h"
#include "battery.h"
#include "led.h"

namespace acid::hardware

{
    class Charger
    {
    public:
        explicit Charger(LedStrip ledStrip);
        uint8_t GetActiveId();
        void Charge(uint8_t id);
        void AddBattery(Battery battery, uint8_t relayPin);
        void UpdateCharged();
        void DisableCharging();
        void MeasureAll();
        void Update();
        void MeasureInactive();
        void setAllChargingStates();

        const std::vector<Relay> &GetRelays() const;
        const std::vector<Battery> &GetBatteries() const;

    private:
        Battery ChargeClosest();
        Battery ChargeFarthest();
        void SetLeds();

    private:
        std::vector<Relay> m_relays{};
        std::vector<Battery> m_batteries{};
        uint8_t m_activeId{INVALID_BATTERY_ID};
        LedStrip m_ledStrip;
    };

} // namespace acid

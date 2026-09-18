#pragma once

#include <ArduinoSTL.h>
#include <vector>
#include "relay.h"
#include "battery.h"
#include <Adafruit_NeoPixel.h>

namespace acid::hardware

{
    class Charger
    {
    public:
        explicit Charger() {}
        uint8_t GetActiveId();
        void Charge(uint8_t id);
        void AddBattery(Battery battery, uint8_t relayPin);
        void UpdateCharged();
        void DisableCharging();
        void MeasureAll();
        void Update();
        void MeasureInactive();
        void AddLeds(uint8_t ledPin, uint8_t ledsPerBattry);
        void setAllChargingStates();

        const std::vector<Relay> &GetRelays() const;

    private:
        Battery ChargeClosest();
        Battery ChargeFarthest();

    private:
        std::vector<Relay> m_relays{};
        std::vector<Battery> m_batteries{};
        uint8_t m_activeId{INVALID_BATTERY_ID};
        Adafruit_NeoPixel m_leds{};
        uint8_t m_ledsPerBattery{};
    };

} // namespace acid

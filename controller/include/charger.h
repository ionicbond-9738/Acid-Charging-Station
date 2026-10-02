#pragma once

#include <etl/vector.h>
#include "relay.h"
#include "battery.h"
#include "led.h"
#include "cereal.h"
#include "util.h"

namespace acid::hardware

{
    class Charger
    {
    public:
        explicit Charger(LedStrip ledStrip, uint8_t chargerId);
        BatteryID GetActiveId();
        void Charge(BatteryID id);
        void AddBattery(Battery battery, uint8_t relayPin);
        void SetBatteryStatus(BatteryID batteryId, BatteryStatus status);
        void UpdateCharged();
        void DisableCharging();
        void MeasureAll();
        void Update();
        void MeasureInactive();
        void SetAllChargingStates();
        void HandleMessage(const cereal::Message &message);
        void SendData(Battery battery, cereal::MessageType msgType);
        bool DoesBatteryExist(BatteryID id);
        etl::optional<Battery *> GetBattery(BatteryID id);

        const uint8_t GetChargerId() const;
        const etl::vector<Relay, MAX_VECTOR_SIZE> &GetRelays() const;
        const etl::vector<Battery, MAX_VECTOR_SIZE> &GetBatteries() const;

    private:
        Battery ChargeClosest();
        Battery ChargeFarthest();
        void SetLeds();

    private:
        etl::vector<Relay, MAX_VECTOR_SIZE> m_relays{};
        etl::vector<Battery, MAX_VECTOR_SIZE> m_batteries{};
        BatteryID m_activeId{INVALID_BATTERY_ID};
        LedStrip m_ledStrip;
        uint8_t m_chargerId;
    };

} // namespace acid

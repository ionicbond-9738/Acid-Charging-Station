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
        void InterpretMessage(std::vector<byte> message);
        BatteryStatus ConvertBatteryStatusFromByte(byte status);
        byte ConvertBatteryStatusFromStatus(BatteryStatus status);
        byte ConvertChargingStateFromState(ChargingState state);
        void SendData();
        bool DoesBatteryExist(BatteryID id);

        const uint8_t GetChargerId() const;
        const std::vector<Relay> &GetRelays() const;
        const std::vector<Battery> &GetBatteries() const;

    private:
        Battery ChargeClosest();
        Battery ChargeFarthest();
        void SetLeds();

    private:
        std::vector<Relay> m_relays{};
        std::vector<Battery> m_batteries{};
        BatteryID m_activeId{INVALID_BATTERY_ID};
        LedStrip m_ledStrip;
        uint8_t m_chargerId;
    };

} // namespace acid

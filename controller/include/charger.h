#pragma once

#include <etl/optional.h>
#include <etl/vector.h>

#include "battery.h"
#include "cereal.h"
#include "led.h"
#include "relay.h"
#include "util.h"

namespace acid::hardware
{
    class Charger
    {
    public:
        Charger(LedStrip &ledStrip, uint8_t chargerId);

        BatteryID GetActiveId() const;

        void AddBattery(Battery battery, uint8_t relayPin);
        void SetBatteryStatus(BatteryID batteryId, BatteryStatus status);

        // Starts charging one battery. Any battery that was charging before
        // is stopped first, so only one relay can ever be active.
        void Charge(BatteryID id);
        void ForceCharge(BatteryID id);
        void DisableCharging();

        // Re-measures every battery and chooses the next one to charge.
        // This is intentionally blocking because the batteries must be
        // disconnected and allowed to settle before they can be measured.
        void Update();

        // Refreshes batteries that are not currently charging.
        void MeasureInactive();

        void HandleMessage(const cereal::Message &message);
        void SendData(const Battery &battery,
                      cereal::MessageType msgType);

        bool DoesBatteryExist(BatteryID id) const;
        etl::optional<Battery *> GetBattery(BatteryID id);

        uint8_t GetChargerId() const;
        const etl::vector<Relay, MAX_VECTOR_SIZE> &GetRelays() const;
        const etl::vector<Battery, MAX_VECTOR_SIZE> &GetBatteries() const;

    private:
        Battery *FindBattery(BatteryID id);
        Relay *FindRelay(BatteryID id);
        Battery *FindBatteryToCharge();

        void MeasureAll();
        void RefreshChargingStates();
        void SetLeds();
        void BroadcastStates();

        // Relays are stored in the same order as m_batteries. FindRelay()
        // translates a battery ID into the matching relay.
        etl::vector<Relay, MAX_VECTOR_SIZE> m_relays{};
        etl::vector<Battery, MAX_VECTOR_SIZE> m_batteries{};
        BatteryID m_activeId{INVALID_BATTERY_ID};
        // Set when a battery is selected manually. While it is valid, the
        // automatic selection is skipped until that battery is charged or
        // disconnected.
        BatteryID m_forcedId{INVALID_BATTERY_ID};
        LedStrip &m_ledStrip;
        uint8_t m_chargerId;
    };

} // namespace acid::hardware

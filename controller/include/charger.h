#pragma once

#include <etl/array.h>
#include <etl/optional.h>
#include <etl/vector.h>

#include "battery.h"
#include "cereal.h"
#include "elapsed.h"
#include "led.h"
#include "relay.h"
#include "util.h"

namespace acid::hardware
{
    class Charger
    {
    public:
        // Time the batteries need to recover after their relay is opened.
        // Measuring earlier reads the charger output instead of the battery.
        static constexpr uint32_t SETTLE_TIME_MS = 3000;

        Charger(LedStrip &ledStrip, uint8_t chargerId);

        BatteryID GetActiveId() const;

        // Returns false when the battery or its relay pin conflicts with an
        // existing battery, relay, or the LED data pin.
        bool AddBattery(Battery battery, uint8_t relayPin);
        void SetBatteryStatus(BatteryID batteryId, BatteryStatus status);

        // Starts charging one battery. Any battery that was charging before
        // is stopped first, so only one relay can ever be active.
        void Charge(BatteryID id);
        void ForceCharge(BatteryID id);
        void DisableCharging();

        // Blocking measurement cycle. Kept for setup and tests.
        void Update();

        // Non-blocking measurement cycle used by AcidRuntime::Loop(). Call
        // BeginMeasurement() to open every relay, wait SETTLE_TIME_MS, then
        // call CompleteMeasurement() to measure and choose the next battery.
        void BeginMeasurement();
        void CompleteMeasurement();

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

        bool HasPinConflict(const Battery &battery, uint8_t relayPin) const;
        ChargingState DetermineChargingState(
            const Battery &battery, size_t index);
        void ApplyChargingState(Battery &battery, size_t index);
        void MeasureAll();
        void RefreshChargingStates();
        void SelectBattery();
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
        // The battery that was charging before the current measurement. It is
        // resumed unless it is now charged or disconnected, so noise does not
        // make the charger hop between batteries.
        BatteryID m_resumeId{INVALID_BATTERY_ID};
        // A force request that arrived while the relays were settling is
        // applied after the measurements complete, never during them.
        BatteryID m_pendingForceId{INVALID_BATTERY_ID};
        bool m_measurementPending{false};
        // Rotates the automatic selection so one battery cannot monopolize
        // the charger while another one waits forever.
        size_t m_nextSelection{0};
        // Number of consecutive measurements that agreed on a state change.
        // A single noisy reading must not stop or restart charging.
        etl::array<uint8_t, MAX_VECTOR_SIZE> m_chargedCount{};
        etl::array<uint8_t, MAX_VECTOR_SIZE> m_rechargeCount{};
        time::ElapsedTime m_settleTimer{};
        time::ElapsedTime m_measureTimer{};
        LedStrip &m_ledStrip;
        uint8_t m_chargerId;
    };

} // namespace acid::hardware

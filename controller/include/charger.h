#include <ArduinoSTL.h>
#include <vector>
#include "relay.h"
#include "battery.h"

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
        void EnableCharging();
        void MeasureAll();
        void Update();
        std::vector<Relay> GetRelays() const;
        void MeasureInactive();

    private:
        Battery ChargeClosest();
        Battery ChargeFarthest();

    private:
        std::vector<Relay> m_relays;
        std::vector<Battery> m_batteries;
        uint8_t m_activeId;
    };
} // namespace acid
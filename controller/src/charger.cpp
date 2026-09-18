#include "battery.h"
#include "charger.h"

namespace acid::hardware
{
    uint8_t Charger::GetActiveId()
    {
        return m_activeId;
    }

    void Charger::Charge(uint8_t id)
    {
        DisableCharging();
        if (id != INVALID_BATTERY_ID)
        {
            m_activeId = id;
            m_relays.at(id).Set(true);
        }
    }

    void Charger::AddBattery(Battery battery, uint8_t relayPin)
    {
        m_batteries.push_back(battery);
        m_relays.push_back(Relay{relayPin});
    }

    void Charger::DisableCharging()
    {
        for (Relay &r : m_relays)
        {
            r.Set(false);
        }
        m_activeId = INVALID_BATTERY_ID;
    }

    void Charger::MeasureAll()
    {
        for (Battery &r : m_batteries)
        {
            r.Measure();
        }
    }

    Battery Charger::ChargeClosest()
    {
        Battery toCharge = m_batteries.at(0);
        for (Battery &battery : m_batteries)
        {
            if (battery.GetWeight() > toCharge.GetWeight() && !battery.IsCharged())
            {
                toCharge = battery;
            }
        }
        return toCharge;
    }

    Battery Charger::ChargeFarthest() // not currently in use
    {
        Battery toCharge = m_batteries.at(0);
        for (const Battery &battery : m_batteries)
        {
            if (battery.GetWeight() < toCharge.GetWeight() && battery.GetWeight() > 0)
            {
                toCharge = battery;
            }
        }
        return toCharge;
    }

    void Charger::UpdateCharged()
    {
        DisableCharging();
        delay(3000);
        MeasureAll();
        Battery toCharge = m_batteries.at(0);
        bool allCharged = true;

        for (Battery &battery : m_batteries)
        {
            if (battery.GetWeight() >= 0 && !battery.IsCharged())
            {
                allCharged = false;
            }
        }

        setAllChargingStates();

        toCharge = ChargeClosest();

        if (toCharge.GetWeight() <= 0 || allCharged)
        {
            DisableCharging();
            return;
            // don't charge if all are charged all none are connected
        }

        toCharge.SetChargingState(ChargingState::CHARGING);
        Charge(toCharge.GetID());
    }

    void Charger::Update()
    {
        uint8_t lastId = m_activeId;
        if (m_batteries.at(m_activeId).IsCharged())
        {
            UpdateCharged();
        }
        if (lastId == m_activeId)
        {
            Charge(m_activeId);
        }
        for (Battery &battery : m_batteries)
        {
            for (uint8_t i = battery.GetID() * m_ledsPerBattery; i < m_ledsPerBattery * (battery.GetID() + 1); i++)
            {
                m_leds.setPixelColor(i, battery.GetChargingState().color);
            }
        }
    }

    const std::vector<Relay> &Charger::GetRelays() const
    {
        return m_relays;
    }

    void Charger::MeasureInactive()
    {
        for (Battery &battery : m_batteries)
        {
            if (battery.GetID() == m_activeId)
            {
                continue;
            }
            battery.Measure();
        }
    }
    void Charger::AddLeds(uint8_t ledPin, uint8_t ledsPerBattry)
    {
        m_leds = Adafruit_NeoPixel(ledsPerBattry * m_batteries.size(), ledPin, NEO_RGB + NEO_KHZ800);
        m_ledsPerBattery = ledsPerBattry;
    }

    void Charger::setAllChargingStates()
    {
        for (Battery &battery : m_batteries)
        {
            if (battery.GetWeight() <= 0)
            {
                battery.SetChargingState(ChargingState::DISCONNECTED);
            }
            else if (battery.IsCharged())
            {
                battery.SetChargingState(ChargingState::CHARGED);
            }
            else
            {
                battery.SetChargingState(ChargingState::IDLE);
            }
        }
    }
}
#pragma once

#include <stdint.h>
namespace acid::hardware
{
    class Relay
    {
    public:
        explicit Relay(uint8_t dataPin);

    public:
        void Set(bool active);
        bool getState() const;
        uint8_t GetPin() const;

    private:
        uint8_t m_dataPin;
        bool m_active{false};
    };
}

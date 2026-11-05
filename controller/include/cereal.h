#pragma once

#include <etl/optional.h>
#include <etl/array.h>
#include "battery.h"

namespace acid::cereal
{
    using byte = uint8_t;
    constexpr size_t MessageLength = 8;
    constexpr byte Header = 0xff;

    enum class MessageType : byte
    {
        SET_STATE = 0,
        SET_VOLTAGE = 1,
        SET_STATUS = 2,
    };

    struct Message
    {
    public:
        MessageType type;
        uint8_t chargerId;
        hardware::BatteryID batteryId;
        float voltage;
        hardware::BatteryStatus status;
        hardware::ChargingState state;

    public:
        etl::array<byte, MessageLength> Serialize();
        static Message Deserialize(const byte *data);
    };

    void Begin();
    void Send(Message msg);
    etl::optional<Message> Read();
}

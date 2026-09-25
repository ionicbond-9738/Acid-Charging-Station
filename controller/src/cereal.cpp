// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "cereal.h"

#include <assert.h>
#include <Arduino.h>

constexpr unsigned long baud = 115200;

namespace acid::cereal
{

  void Begin()
  {
    Serial.begin(baud);
    while (!Serial)
      ; // Optional: Wait for native USB serial ports to connect
  }

  void Send(Message msg)
  {
    auto serialized = msg.Serialize();
    Serial.write(serialized.data(), MessageLength);
  }

  etl::optional<Message> Read()
  {
    byte incoming[MessageLength];
    size_t bytesRead = 0;

    while (Serial.available() && bytesRead < MessageLength)
    {
      incoming[bytesRead] = Serial.read();
      bytesRead++;

      if (bytesRead == MessageLength)
      {
        return Message::Deserialize(incoming);
      }
    }

    return {};
  }

  etl::array<byte, MessageLength> Message::Serialize()
  {
    etl::array<byte, MessageLength> data{};

    data[0] = static_cast<byte>(type);
    data[1] = chargerId;
    data[2] = batteryId;
    data[3] = static_cast<int>(voltage);
    data[4] = static_cast<byte>(voltage * 100) % 100;
    data[5] = hardware::BatteryStatus::ToByte(status);
    data[6] = hardware::ChargingState::ToByte(state);

    return data;
  }

  Message Message::Deserialize(const byte *data)
  {
    Message message;

    message.type = static_cast<MessageType>(data[0]);
    message.chargerId = data[1];
    message.batteryId = data[2];
    message.voltage = static_cast<float>(data[3]) + static_cast<float>(data[4]) / 100.0f;
    message.status = hardware::BatteryStatus::FromByte(data[5]);
    message.state = hardware::ChargingState::FromByte(data[6]);

    return message;
  }

} // namespace acid
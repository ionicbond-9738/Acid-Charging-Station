// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "cereal.h"

#include <Arduino.h>
#include <assert.h>

constexpr unsigned long baud = 115200;

namespace acid::cereal {

void Begin() {
  Serial.begin(baud);
  while (!Serial)
    ; // Optional: Wait for native USB serial ports to connect
}

void Send(Message msg) {
  auto serialized = msg.Serialize();
  Serial.write(serialized.data(), serialized.size());
}

etl::optional<Message> Read() {
  static byte incoming[MessageLength];
  static size_t bytesRead = 0;

  while (Serial.available()) {
    const byte value = Serial.read();

    // Every frame starts with 0xff, and no payload field can contain it.
    // Restarting on every header keeps the parser aligned after a corrupted
    // or partial frame instead of deserializing shifted bytes forever.
    if (value == Header) {
      incoming[0] = Header;
      bytesRead = 1;
      continue;
    }

    if (bytesRead == 0) {
      continue;
    }

    incoming[bytesRead++] = value;

    if (bytesRead == MessageLength) {
      bytesRead = 0;

      // Reject frames with impossible field values instead of acting on a
      // corrupted message (for example, a random charging state).
      const bool valid =
          incoming[1] <= static_cast<byte>(MessageType::SET_STATUS) &&
          incoming[6] <=
              hardware::BatteryStatus::ToByte(hardware::BatteryStatus::BAD) &&
          incoming[7] <=
              hardware::ChargingState::ToByte(hardware::ChargingState::FAULT);

      if (valid) {
        return Message::Deserialize(incoming);
      }
    }
  }

  return {};
}

etl::array<byte, MessageLength> Message::Serialize() {
  etl::array<byte, MessageLength> data{};

  data[0] = Header;
  data[1] = static_cast<byte>(type);
  data[2] = chargerId;
  data[3] = batteryId;
  data[4] = static_cast<int>(voltage);
  data[5] = static_cast<int>(voltage * 100) % 100;
  data[6] = hardware::BatteryStatus::ToByte(status);
  data[7] = hardware::ChargingState::ToByte(state);

  return data;
}

Message Message::Deserialize(const byte *data) {
  Message message;

  message.type = static_cast<MessageType>(data[1]);
  message.chargerId = data[2];
  message.batteryId = data[3];
  message.voltage =
      static_cast<float>(data[4]) + static_cast<float>(data[5]) / 100.0f;
  message.status = hardware::BatteryStatus::FromByte(data[6]);
  message.state = hardware::ChargingState::FromByte(data[7]);

  return message;
}

} // namespace acid::cereal

// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "cereal.h"
#include <Arduino.h>
#include <vector>

constexpr unsigned long baud = 9600;

namespace acid {

void cereal::Begin() {
  Serial.begin(baud);
  while (!Serial)
    ; // Optional: Wait for native USB serial ports to connect
}

void cereal::Send(byte data[]) {
  // type, chargerId, BatteryId, voltage(2), status, state
  Serial.write(data, 7);
}

std::vector<byte> cereal::Read() {
    std::vector<byte> incomingData;

    while (Serial.available()) {
        byte b = Serial.read();
        if (b == -1) break;

        incomingData.push_back(b);

        if (incomingData.size() == 7) {
            return incomingData;
        }
    }

    return {1, 0, 0, 0, 0, 0, 0};
}

} // namespace acid

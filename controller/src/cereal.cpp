// Copyright (c) 2026 Team Ionic Bond 9738.
// Open Source Software; you can modify and/or share it under the terms of
// the GNU General Public License v3.0 or later.

#include "cereal.h"
#include <Arduino.h>
#include <pb_decode.h>
#include <pb_encode.h>

constexpr unsigned long baud = 9600;

const pb_msgdesc_t *acid::cereal::generated::DataProto_fields =
    &acid_cereal_generated_DataProto_msg;

void acid::cereal::Begin() {
  Serial.begin(baud);
  while (!Serial)
    ; // Optional: Wait for native USB serial ports to connect
}

void acid::cereal::Send(acid::cereal::generated::DataProto data) {
  uint8_t buffer[acid::cereal::generated::DataProto_size];
  pb_ostream_t stream = pb_ostream_from_buffer(buffer, sizeof(buffer));

  // Encode the Protobuf struct into the buffer
  if (pb_encode(&stream, acid::cereal::generated::DataProto_fields, &data)) {
    uint16_t message_length = stream.bytes_written;

    // Send 2-byte length header (Low byte, then High byte)
    Serial.write((uint8_t)(message_length & 0xFF));
    Serial.write((uint8_t)((message_length >> 8) & 0xFF));

    // Send the payload
    Serial.write(buffer, message_length);
  }
}

acid::cereal::generated::DataProto acid::cereal::Read() {
  // Return an empty/zero-initialized struct if no data is available
  acid::cereal::generated::DataProto data =
      acid::cereal::generated::DataProto_init_zero;

  // Check if the 2-byte length header has arrived
  if (Serial.available() < 2) {
    return data;
  }

  // Read the 2-byte length header
  uint8_t lowByte = Serial.read();
  uint8_t highByte = Serial.read();
  uint16_t message_length = (highByte << 8) | lowByte;

  // Guard against buffer overflow
  if (message_length > acid::cereal::generated::DataProto_size) {
    // Flush incoming stream to recover baseline
    while (Serial.available() > 0)
      Serial.read();
    return data;
  }

  // Wait for the full payload to arrive with a 1-second timeout
  unsigned long timeout = millis();
  while (Serial.available() < message_length) {
    if (millis() - timeout > 1000) {
      return data; // Timeout failure
    }
  }

  // Read payload into temporary buffer
  uint8_t buffer[acid::cereal::generated::DataProto_size];
  Serial.readBytes(buffer, message_length);

  // Decode the stream into our struct
  pb_istream_t stream = pb_istream_from_buffer(buffer, message_length);
  if (!pb_decode(&stream, acid::cereal::generated::DataProto_fields, &data)) {
    // Optional: Handle decode errors here if needed
    return acid::cereal::generated::DataProto_init_zero;
  }

  return data;
}

#pragma once

#include <stdint.h>

namespace acid::hardware
{
  constexpr uint8_t INVALID_BATTERY_ID = UINT8_MAX;
  using BatteryID = uint8_t;
  using byte = uint8_t;

  struct BatteryStatus
  {
  public:
    float weight;

    static const BatteryStatus GOOD;
    static const BatteryStatus FAIR;
    static const BatteryStatus BAD;

    static BatteryStatus FromByte(byte status);
    static byte ToByte(BatteryStatus status);
  };

  inline constexpr BatteryStatus BatteryStatus::GOOD{1};
  inline constexpr BatteryStatus BatteryStatus::FAIR{0.5};
  inline constexpr BatteryStatus BatteryStatus::BAD{0.25};

  struct ChargingState
  {
    uint32_t color;
    uint8_t id;

    static const ChargingState CHARGED;
    static const ChargingState CHARGING;
    static const ChargingState IDLE;
    static const ChargingState DISCONNECTED;
    static const ChargingState FAULT;

    static byte ToByte(ChargingState state);
    static ChargingState FromByte(byte data);
  };

  inline constexpr ChargingState ChargingState::CHARGED{0xff0000, 0};
  inline constexpr ChargingState ChargingState::CHARGING{0xFFFF00, 1};
  inline constexpr ChargingState ChargingState::IDLE{0x0000FF, 2};
  inline constexpr ChargingState ChargingState::DISCONNECTED{0x000000, 3};
  inline constexpr ChargingState ChargingState::FAULT{0xff66c4, 4};

  class Battery
  {
  public:
    explicit Battery(BatteryID id, uint8_t measurePin, BatteryStatus status);

  public:
    float Measure();
    bool IsCharged() const;
    bool NeedsRecharge() const;
    bool IsDisconnected() const;

    void SetStatus(BatteryStatus status);
    void SetChargingState(ChargingState state);

    float GetLastVoltage() const;
    BatteryID GetID() const;
    uint8_t GetMeasurePin() const;
    float GetWeight() const;
    BatteryStatus GetStatus() const;
    ChargingState GetChargingState() const;

  private:
    float m_lastVoltage{0.0};
    BatteryID m_id;
    uint8_t m_measurePin;
    BatteryStatus m_status;
    ChargingState m_chargingState{ChargingState::IDLE};
    bool m_hasVoltage{false};
  };
} // namespace acid::hardware

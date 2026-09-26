export const MessageType = {
  SET_STATE: 0,
  SET_VOLTAGE: 1,
  SET_STATUS: 2,
  UNKNOWN: 99,
} as const;

export type MessageType = (typeof MessageType)[keyof typeof MessageType];

export const BatteryStatus = {
  GOOD: 0,
  FAIR: 1,
  BAD: 2,
} as const;

export type BatteryStatus = (typeof BatteryStatus)[keyof typeof BatteryStatus];

export const ChargingState = {
  CHARGED: 0,
  CHARGING: 1,
  IDLE: 2,
  DISCONNECTED: 3,
  FAULT: 4,
} as const;

export type ChargingState = (typeof ChargingState)[keyof typeof ChargingState];

export class CerealMessage {
  public msgType: MessageType = MessageType.UNKNOWN;
  public chargerId: number = -1;
  public batteryId: number = -1;
  public voltage: number = 0.0;
  public status: BatteryStatus = BatteryStatus.BAD;
  public state: ChargingState = ChargingState.DISCONNECTED;

  public Serialize(): Uint8Array {
    return new Uint8Array([
      this.msgType,
      this.chargerId,
      this.batteryId,
      Math.trunc(this.voltage),
      Math.trunc((this.voltage * 100) % 100),
      this.status,
      this.state,
    ]);
  }

  public static Deserialize(data: Uint8Array): CerealMessage {
    if (data.length != 7) {
      throw new Error(
        `Invalid message length: expected 7 bytes, got ${data.length}`,
      );
    }

    const message = new CerealMessage();

    message.msgType = data[0] as MessageType;
    message.chargerId = data[1];
    message.batteryId = data[2];
    message.voltage = data[3] + data[4] / 100;
    message.status = data[5] as BatteryStatus;
    message.state = data[6] as ChargingState;

    return message;
  }
}

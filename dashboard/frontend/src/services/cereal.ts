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

  public constructor({
    msgType = MessageType.UNKNOWN,
    chargerId = -1,
    batteryId = -1,
    voltage = 0.0,
    status = BatteryStatus.BAD,
    state = ChargingState.DISCONNECTED,
  }: {
    msgType?: MessageType;
    chargerId?: number;
    batteryId?: number;
    voltage?: number;
    status?: BatteryStatus;
    state?: ChargingState;
  }) {
    this.msgType = msgType;
    this.chargerId = chargerId;
    this.batteryId = batteryId;
    this.voltage = voltage;
    this.status = status;
    this.state = state;
  }

  public Serialize(): Uint8Array {
    const voltageWhole = Math.floor(this.voltage);
    const voltageFraction = Math.round((this.voltage - voltageWhole) * 100);

    return new Uint8Array([
      this.msgType,
      this.chargerId,
      this.batteryId,
      voltageWhole,
      voltageFraction,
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

    const message: CerealMessage = new CerealMessage({
      msgType: data[0] as MessageType,
      chargerId: data[1],
      batteryId: data[2],
      voltage: data[3] + data[4] / 100,
      status: data[5] as BatteryStatus,
      state: data[6] as ChargingState,
    });

    return message;
  }
}

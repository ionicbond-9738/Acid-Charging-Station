import { ChargingState, BatteryStatus } from "./services/cereal.ts";

export interface BatteryData {
  charger: number;
  id: number;
  voltage: number;
  state: ChargingState;
  status: BatteryStatus;
}

export const stateData: Record<
  ChargingState,
  {
    text: string;
    color: string;
  }
> = {
  0: {
    text: "FULL",
    color: "#22c55e",
  },
  1: {
    text: "CHARGING",
    color: "#facc15",
  },
  2: {
    text: "IDLE",
    color: "#60a5fa",
  },
  3: {
    text: "DISCONNECTED",
    color: "#94a3b8",
  },
  4: {
    text: "ERROR",
    color: "#ef4444",
  },
};

export function getPrecentage(voltage: number) {
  return Math.min((voltage / 13) * 100, 100);
}

export interface ChargingStateProps {
  state: ChargingState;
}

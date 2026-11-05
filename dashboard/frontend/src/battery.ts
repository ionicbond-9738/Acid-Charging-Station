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

// Resting voltage range of a 12 V lead-acid battery. 10.5 V is empty and
// 12.8 V is full, so percentages do not start at 0 V.
const EMPTY_VOLTAGE = 10.5;
const FULL_VOLTAGE = 12.8;

export function getPrecentage(voltage: number) {
  const percentage =
    ((voltage - EMPTY_VOLTAGE) / (FULL_VOLTAGE - EMPTY_VOLTAGE)) * 100;
  return Math.min(Math.max(percentage, 0), 100);
}

export interface ChargingStateProps {
  state: ChargingState;
}

export interface BatteryData {
  id: number;
  voltage: number;
  state: BatteryState;
  status: BatteryStatus;
}

export type BatteryStatus = "GOOD" | "FAIR" | "BAD";

export type BatteryState =
  | "idle"
  | "charging"
  | "full"
  | "disconnected"
  | "error";

export const stateData: Record<
  BatteryState,
  {
    text: string;
    color: string;
  }
> = {
  idle: {
    text: "IDLE",
    color: "#60a5fa",
  },
  charging: {
    text: "CHARGING",
    color: "#facc15",
  },
  full: {
    text: "FULL",
    color: "#22c55e",
  },
  disconnected: {
    text: "DISCONNECTED",
    color: "#94a3b8",
  },
  error: {
    text: "ERROR",
    color: "#ef4444",
  },
};

export function getPrecentage(voltage: number) {
  return Math.min((voltage / 13) * 100, 100);
}

export interface BatteryStateProps {
  state: BatteryState;
}

import { createContext, useContext, useState, type ReactNode } from "react";
import type { BatteryData } from "./battery";

interface BatteryContextType {
  batteries: BatteryData[];
  setBatteries: React.Dispatch<React.SetStateAction<BatteryData[]>>;
}

const BatteryContext = createContext<BatteryContextType | null>(null);

export function BatteryProvider({ children }: { children: ReactNode }) {
  const [batteries, setBatteries] = useState<BatteryData[]>([
    {
      id: 1,
      voltage: 12.1,
      state: "charging",
      status: "GOOD",
    },
    {
      id: 2,
      voltage: 12.1,
      state: "charging",
      status: "GOOD",
    },
    {
      id: 3,
      voltage: 11.8,
      state: "idle",
      status: "GOOD",
    },
    {
      id: 4,
      voltage: 12.6,
      state: "full",
      status: "GOOD",
    },
    {
      id: 5,
      voltage: 11.4,
      state: "idle",
      status: "GOOD",
    },
    {
      id: 6,
      voltage: 0,
      state: "disconnected",
      status: "GOOD",
    },
    {
      id: 7,
      voltage: 12.1,
      state: "charging",
      status: "GOOD",
    },
    {
      id: 8,
      voltage: 11.8,
      state: "idle",
      status: "GOOD",
    },
    {
      id: 9,
      voltage: 12.6,
      state: "full",
      status: "GOOD",
    },
    {
      id: 10,
      voltage: 11.4,
      state: "error",
      status: "GOOD",
    },
  ]);

  return (
    <BatteryContext.Provider value={{ batteries, setBatteries }}>
      {children}
    </BatteryContext.Provider>
  );
}

export function useBatteries() {
  const context = useContext(BatteryContext);

  if (!context) {
    throw new Error("useBatteries must be used inside BatteryProvider");
  }

  return context;
}

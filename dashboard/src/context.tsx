import { createContext, useContext, useState, type ReactNode } from "react";
import type { BatteryData } from "./battery";
import { Bridge } from "./services/bridge";
import { BatteryStatus, CerealMessage, ChargingState } from "./services/cereal";

interface BatteryContextType {
  batteries: Map<number, BatteryData>;
  setBatteries: React.Dispatch<React.SetStateAction<Map<number, BatteryData>>>;
}

const BatteryContext = createContext<BatteryContextType | null>(null);

export function BatteryProvider({ children }: { children: ReactNode }) {
  const [bridge] = useState<Bridge>(new Bridge());

  const [batteries, setBatteries] = useState<Map<number, BatteryData>>(
    new Map([
      [
        1,
        {
          charger: 0,
          id: 1,
          voltage: 12.1,
          state: ChargingState.CHARGING,
          status: BatteryStatus.FAIR,
        },
      ],
      [
        2,
        {
          charger: 0,
          id: 2,
          voltage: 12.6,
          state: ChargingState.CHARGED,
          status: BatteryStatus.GOOD,
        },
      ],
      [
        3,
        {
          charger: 1,
          id: 3,
          voltage: 11.8,
          state: ChargingState.IDLE,
          status: BatteryStatus.GOOD,
        },
      ],
      [
        4,
        {
          charger: 1,
          id: 4,
          voltage: 12.3,
          state: ChargingState.CHARGING,
          status: BatteryStatus.FAIR,
        },
      ],
      [
        5,
        {
          charger: 1,
          id: 5,
          voltage: 10.9,
          state: ChargingState.IDLE,
          status: BatteryStatus.BAD,
        },
      ],
      [
        6,
        {
          charger: 2,
          id: 6,
          voltage: 12.7,
          state: ChargingState.CHARGED,
          status: BatteryStatus.GOOD,
        },
      ],
      [
        7,
        {
          charger: 2,
          id: 7,
          voltage: 12.0,
          state: ChargingState.CHARGING,
          status: BatteryStatus.FAIR,
        },
      ],
      [
        8,
        {
          charger: 2,
          id: 8,
          voltage: 11.5,
          state: ChargingState.IDLE,
          status: BatteryStatus.BAD,
        },
      ],
      [
        9,
        {
          charger: 3,
          id: 9,
          voltage: 12.4,
          state: ChargingState.CHARGING,
          status: BatteryStatus.GOOD,
        },
      ],
      [
        10,
        {
          charger: 3,
          id: 10,
          voltage: 12.8,
          state: ChargingState.CHARGED,
          status: BatteryStatus.GOOD,
        },
      ],
    ]),
  );

  const updateBattery = (
    batteryId: number,
    update: Partial<BatteryData>,
  ): void => {
    setBatteries((currentBatteries) => {
      const currentBattery = currentBatteries.get(batteryId);

      const updatedBatteries = new Map(currentBatteries);

      updatedBatteries.set(batteryId, {
        id: batteryId,
        charger: 0,
        voltage: 0,
        status: BatteryStatus.BAD,
        state: ChargingState.DISCONNECTED,
        ...currentBattery,
        ...update,
      });

      return updatedBatteries;
    });
  };

  bridge.onMessage((msg) => {
    const deserialized: CerealMessage = CerealMessage.Deserialize(msg);

    updateBattery(deserialized.batteryId, {
      id: deserialized.batteryId,
      charger: deserialized.chargerId,
      status: deserialized.status,
      state: deserialized.state,
      voltage: deserialized.voltage,
    });
  });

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

import React, {
  createContext,
  useContext,
  useEffect,
  useState,
  type ReactNode,
} from "react";
import type { BatteryData } from "./battery";
import { BatteryStatus, CerealMessage, ChargingState } from "./services/cereal";
import { Bridge } from "./services/bridge";
import {
  loadHistories,
  saveHistory,
  type BatteryHistory,
  type ChargeSession,
} from "./services/charge_history";

interface BatteryContextType {
  batteries: Map<number, BatteryData>;
  histories: Map<number, BatteryHistory>;
  setBatteries: React.Dispatch<React.SetStateAction<Map<number, BatteryData>>>;
  updateBattery: (batteryId: number, update: Partial<BatteryData>) => void;
}

const BatteryContext = createContext<BatteryContextType | null>(null);

export function BatteryProvider({ children }: { children: ReactNode }) {
  const [batteries, setBatteries] = useState<Map<number, BatteryData>>(
    new Map([
      // [
      //   1,
      //   {
      //     id: 1,
      //     charger: 1,
      //     status: BatteryStatus.FAIR,
      //     state: ChargingState.IDLE,
      //     voltage: 12.0,
      //   },
      // ],
    ]),
  );

  const [histories, setHistories] = useState<Map<number, BatteryHistory>>(
    new Map(),
  );

  /*
   *  Active sessions are intentionally kept separate from completed history.
   * A battery can only have one active charging * session at a time. */
  const [, /*activeSessions */ setActiveSessions] = useState<
    Map<number, ChargeSession>
  >(new Map());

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

  const startChargeSession = (batteryId: number, voltage: number): void => {
    const session: ChargeSession = {
      id: crypto.randomUUID(),
      batteryId,
      startedAt: new Date().toISOString(),
      endedAt: null,
      startVoltage: voltage,
      measurements: [{ elapsedSeconds: 0, voltage }],
    };
    setActiveSessions((currentSessions) => {
      const updatedSessions = new Map(currentSessions);
      updatedSessions.set(batteryId, session);
      return updatedSessions;
    });
  };

  const recordChargeMeasurement = (
    batteryId: number,
    voltage: number,
  ): void => {
    setActiveSessions((currentSessions) => {
      const session = currentSessions.get(batteryId);
      if (session === undefined) {
        return currentSessions;
      }
      const now = Date.now();
      const startedAt = new Date(session.startedAt).getTime();
      const elapsedSeconds = (now - startedAt) / 1000;
      const updatedSession: ChargeSession = {
        ...session,
        measurements: [...session.measurements, { elapsedSeconds, voltage }],
      };
      const updatedSessions = new Map(currentSessions);
      updatedSessions.set(batteryId, updatedSession);
      return updatedSessions;
    });
  };

  const finishChargeSession = (batteryId: number, voltage: number): void => {
    setActiveSessions((currentSessions) => {
      const session = currentSessions.get(batteryId);

      if (session === undefined) {
        return currentSessions;
      }

      const now = Date.now();
      const startedAt = new Date(session.startedAt).getTime();
      const elapsedSeconds = (now - startedAt) / 1000;

      const completedSession: ChargeSession = {
        ...session,
        endedAt: new Date().toISOString(),
        measurements: [...session.measurements, { elapsedSeconds, voltage }],
      };

      setHistories((currentHistories) => {
        const existingHistory = currentHistories.get(batteryId);

        const updatedHistory: BatteryHistory =
          existingHistory === undefined
            ? {
                batteryId,
                sessions: [completedSession],
              }
            : {
                ...existingHistory,
                sessions: [...existingHistory.sessions, completedSession],
              };

        const updatedHistories = new Map(currentHistories);
        updatedHistories.set(batteryId, updatedHistory);

        void saveHistory(updatedHistory);

        return updatedHistories;
      });

      const updatedSessions = new Map(currentSessions);
      updatedSessions.delete(batteryId);

      return updatedSessions;
    });
  };

  const handleMessage = (msg: Uint8Array): void => {
    const deserialized = CerealMessage.Deserialize(msg);
    const previousBattery = batteries.get(deserialized.batteryId);
    const previousState = previousBattery?.state;
    const newState = deserialized.state;

    if (msg[6] > 4) {
      /*
      probably due to noise in serial comm sometimes id 6 becomes absolute horrid darling
      */
      return; // super magic cool code
    }

    if (
      newState === ChargingState.CHARGING &&
      previousState !== ChargingState.CHARGING
    ) {
      // A new charging cycle started.
      startChargeSession(deserialized.batteryId, deserialized.voltage);
    } else if (
      newState === ChargingState.CHARGING &&
      previousState === ChargingState.CHARGING
    ) {
      // A voltage measurement during an * already-active charging session.
      recordChargeMeasurement(deserialized.batteryId, deserialized.voltage);
    } else if (
      newState === ChargingState.CHARGED &&
      previousState === ChargingState.CHARGING
    ) {
      //  Charging finished.  The final measurement is recorded * before the session is closed.
      finishChargeSession(deserialized.batteryId, deserialized.voltage);
    }

    updateBattery(deserialized.batteryId, {
      id: deserialized.batteryId,
      charger: deserialized.chargerId,
      status: deserialized.status,
      state: deserialized.state,
      voltage: deserialized.voltage,
    });
  };

  useEffect(() => {
    const bridge = Bridge.getInstance();

    const unsubscribe = bridge.onMessage(handleMessage);

    return unsubscribe;
  }, []);

  useEffect(() => {
    void loadHistories().then(setHistories);
  }, []);

  return (
    <BatteryContext.Provider
      value={{ batteries, histories, setBatteries, updateBattery }}
    >
      {" "}
      {children}{" "}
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

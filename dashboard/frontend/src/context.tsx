import {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useReducer,
  type ReactNode,
} from "react";
import type { BatteryData } from "./battery";
import { BatteryStatus, CerealMessage, ChargingState } from "./services/cereal";
import { Bridge } from "./services/bridge";
import type { BatteryHistory, ChargeSession } from "./services/charge_history";

interface BatteryContextType {
  batteries: Map<number, BatteryData>;
  histories: Map<number, BatteryHistory>;
  updateBattery: (batteryId: number, update: Partial<BatteryData>) => void;
}

interface BatteryState {
  batteries: Map<number, BatteryData>;
  activeSessions: Map<number, ChargeSession>;
  histories: Map<number, BatteryHistory>;
}

interface BatteryUpdateAction {
  type: "update";
  batteryId: number;
  update: Partial<BatteryData>;
  now: number;
  sessionId: string;
}

type BatteryAction = BatteryUpdateAction;

const BatteryContext = createContext<BatteryContextType | null>(null);

const initialState: BatteryState = {
  batteries: new Map(),
  activeSessions: new Map(),
  histories: new Map(),
};

function getElapsedSeconds(session: ChargeSession, now: number): number {
  const startedAt = new Date(session.startedAt).getTime();
  return Math.max(0, (now - startedAt) / 1000);
}

function startSession(
  batteryId: number,
  voltage: number,
  now: number,
  sessionId: string,
): ChargeSession {
  return {
    id: sessionId,
    batteryId,
    startedAt: new Date(now).toISOString(),
    endedAt: null,
    startVoltage: voltage,
    measurements: [{ elapsedSeconds: 0, voltage }],
  };
}

function withMeasurement(
  session: ChargeSession,
  voltage: number,
  now: number,
): ChargeSession {
  return {
    ...session,
    measurements: [
      ...session.measurements,
      { elapsedSeconds: getElapsedSeconds(session, now), voltage },
    ],
  };
}

function finishSession(
  session: ChargeSession,
  voltage: number,
  now: number,
): ChargeSession {
  return {
    ...withMeasurement(session, voltage, now),
    endedAt: new Date(now).toISOString(),
  };
}

function batteryReducer(
  state: BatteryState,
  action: BatteryAction,
): BatteryState {
  const previousBattery = state.batteries.get(action.batteryId);
  const updatedBattery: BatteryData = {
    id: action.batteryId,
    charger: 0,
    voltage: 0,
    status: BatteryStatus.BAD,
    state: ChargingState.DISCONNECTED,
    ...previousBattery,
    ...action.update,
  };

  const batteries = new Map(state.batteries);
  batteries.set(action.batteryId, updatedBattery);

  let activeSessions = state.activeSessions;
  let histories = state.histories;

  const previousState = previousBattery?.state;
  const newState = updatedBattery.state;
  const existingSession = activeSessions.get(action.batteryId);

  if (newState === ChargingState.CHARGING) {
    activeSessions = new Map(activeSessions);
    const session =
      existingSession === undefined ||
      previousState !== ChargingState.CHARGING
        ? startSession(
            action.batteryId,
            updatedBattery.voltage,
            action.now,
            action.sessionId,
          )
        : withMeasurement(existingSession, updatedBattery.voltage, action.now);
    activeSessions.set(action.batteryId, session);
  } else if (existingSession !== undefined) {
    // Charging stopped for any reason (fully charged, manual stop, or the
    // battery was unplugged), so close the active session once.
    const completedSession = finishSession(
      existingSession,
      updatedBattery.voltage,
      action.now,
    );

    activeSessions = new Map(activeSessions);
    activeSessions.delete(action.batteryId);

    const existingHistory = histories.get(action.batteryId);
    histories = new Map(histories);
    histories.set(
      action.batteryId,
      existingHistory === undefined
        ? {
            batteryId: action.batteryId,
            sessions: [completedSession],
          }
        : {
            ...existingHistory,
            sessions: [...existingHistory.sessions, completedSession],
          },
    );
  }

  return { batteries, activeSessions, histories };
}

function createUpdateAction(
  batteryId: number,
  update: Partial<BatteryData>,
): BatteryUpdateAction {
  return {
    type: "update",
    batteryId,
    update,
    now: Date.now(),
    sessionId: crypto.randomUUID(),
  };
}

export function BatteryProvider({ children }: { children: ReactNode }) {
  const [state, dispatch] = useReducer(batteryReducer, initialState);

  const updateBattery = useCallback(
    (batteryId: number, update: Partial<BatteryData>): void => {
      dispatch(createUpdateAction(batteryId, update));
    },
    [],
  );

  const handleMessage = useCallback((msg: Uint8Array): void => {
    if (msg.length !== 7) {
      return;
    }

    // Ignore corrupted frames before they can reach the state.
    if (msg[5] > BatteryStatus.BAD || msg[6] > ChargingState.FAULT) {
      return;
    }

    const message = CerealMessage.Deserialize(msg);

    dispatch(
      createUpdateAction(message.batteryId, {
        id: message.batteryId,
        charger: message.chargerId,
        status: message.status,
        state: message.state,
        voltage: message.voltage,
      }),
    );
  }, []);

  useEffect(() => {
    const bridge = Bridge.getInstance();
    const unsubscribe = bridge.onMessage(handleMessage);

    return unsubscribe;
  }, [handleMessage]);

  return (
    <BatteryContext.Provider
      value={{
        batteries: state.batteries,
        histories: state.histories,
        updateBattery,
      }}
    >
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

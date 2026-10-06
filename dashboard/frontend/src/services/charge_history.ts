export interface ChargeMeasurement {
  elapsedSeconds: number;
  voltage: number;
}

export interface ChargeSession {
  id: string;
  batteryId: number;
  startedAt: string;
  endedAt: string | null;
  startVoltage: number;
  measurements: ChargeMeasurement[];
}

export interface ChargeEstimatePoint {
  startVoltage: number;
  timeToTargetSeconds: number;
}

export interface BatteryHistory {
  batteryId: number;
  sessions: ChargeSession[];
}

export interface CachedEstimate {
  targetVoltage: number;
  points: ChargeEstimatePoint[];
}

function interpolateTimeToVoltage(
  previous: ChargeMeasurement,
  current: ChargeMeasurement,
  targetVoltage: number,
): number {
  const voltageDifference = current.voltage - previous.voltage;

  if (voltageDifference === 0) {
    return current.elapsedSeconds;
  }

  const targetDifference = targetVoltage - previous.voltage;
  const fraction = targetDifference / voltageDifference;

  return (
    previous.elapsedSeconds +
    fraction * (current.elapsedSeconds - previous.elapsedSeconds)
  );
}

export function getTimeToVoltage(
  session: ChargeSession,
  targetVoltage: number,
): number | null {
  if (session.measurements.length === 0) {
    return null;
  }

  for (let index = 0; index < session.measurements.length; index++) {
    const current = session.measurements[index];

    if (current.voltage >= targetVoltage) {
      if (index === 0) {
        return current.elapsedSeconds;
      }

      const previous = session.measurements[index - 1];

      return interpolateTimeToVoltage(previous, current, targetVoltage);
    }
  }

  return null;
}

export function getEstimatePoints(
  sessions: ChargeSession[],
  targetVoltage: number,
): ChargeEstimatePoint[] {
  return sessions
    .map((session) => {
      const timeToTargetSeconds = getTimeToVoltage(session, targetVoltage);

      if (timeToTargetSeconds === null) {
        return null;
      }

      return {
        startVoltage: session.startVoltage,
        timeToTargetSeconds,
      };
    })
    .filter((point): point is ChargeEstimatePoint => point !== null)
    .sort((first, second) => first.startVoltage - second.startVoltage);
}

export function estimateChargeTime(
  points: ChargeEstimatePoint[],
  startVoltage: number,
): number | null {
  if (points.length === 0) {
    return null;
  }

  if (points.length === 1) {
    return points[0].timeToTargetSeconds;
  }

  for (const point of points) {
    if (point.startVoltage === startVoltage) {
      return point.timeToTargetSeconds;
    }
  }

  if (startVoltage < points[0].startVoltage) {
    return null;
  }

  const lastPoint = points[points.length - 1];

  if (startVoltage > lastPoint.startVoltage) {
    return null;
  }

  for (let index = 1; index < points.length; index++) {
    const lower = points[index - 1];
    const upper = points[index];

    if (
      lower.startVoltage <= startVoltage &&
      startVoltage <= upper.startVoltage
    ) {
      const voltageDifference = upper.startVoltage - lower.startVoltage;

      if (voltageDifference === 0) {
        return (lower.timeToTargetSeconds + upper.timeToTargetSeconds) / 2;
      }

      const fraction = (startVoltage - lower.startVoltage) / voltageDifference;

      return (
        lower.timeToTargetSeconds +
        fraction * (upper.timeToTargetSeconds - lower.timeToTargetSeconds)
      );
    }
  }

  return null;
}

export function formatDuration(seconds: number): string {
  const totalMinutes = Math.round(seconds / 60);
  const hours = Math.floor(totalMinutes / 60);
  const minutes = totalMinutes % 60;

  if (hours === 0) {
    return `${minutes} min`;
  }

  if (minutes === 0) {
    return `${hours}h`;
  }

  return `${hours}h ${minutes}m`;
}

/*
 * IndexedDB
 */

const DATABASE_NAME = "acid";
const DATABASE_VERSION = 1;
const HISTORY_STORE = "batteryHistory";

function openDatabase(): Promise<IDBDatabase> {
  return new Promise((resolve, reject) => {
    const request = indexedDB.open(DATABASE_NAME, DATABASE_VERSION);

    request.onupgradeneeded = () => {
      const database = request.result;

      if (!database.objectStoreNames.contains(HISTORY_STORE)) {
        database.createObjectStore(HISTORY_STORE, {
          keyPath: "batteryId",
        });
      }
    };

    request.onsuccess = () => {
      resolve(request.result);
    };

    request.onerror = () => {
      reject(request.error);
    };
  });
}

export async function loadHistories(): Promise<Map<number, BatteryHistory>> {
  const database = await openDatabase();

  return new Promise((resolve, reject) => {
    const transaction = database.transaction(HISTORY_STORE, "readonly");

    const store = transaction.objectStore(HISTORY_STORE);
    const request = store.getAll();

    request.onsuccess = () => {
      const histories = request.result as BatteryHistory[];

      const result = new Map<number, BatteryHistory>();

      for (const history of histories) {
        result.set(history.batteryId, history);
      }

      database.close();
      resolve(result);
    };

    request.onerror = () => {
      database.close();
      reject(request.error);
    };
  });
}

export async function saveHistory(history: BatteryHistory): Promise<void> {
  const database = await openDatabase();

  return new Promise((resolve, reject) => {
    const transaction = database.transaction(HISTORY_STORE, "readwrite");

    const store = transaction.objectStore(HISTORY_STORE);

    store.put(history);

    transaction.oncomplete = () => {
      database.close();
      resolve();
    };

    transaction.onerror = () => {
      database.close();
      reject(transaction.error);
    };
  });
}

export async function deleteHistory(batteryId: number): Promise<void> {
  const database = await openDatabase();

  return new Promise((resolve, reject) => {
    const transaction = database.transaction(HISTORY_STORE, "readwrite");

    transaction.objectStore(HISTORY_STORE).delete(batteryId);

    transaction.oncomplete = () => {
      database.close();
      resolve();
    };

    transaction.onerror = () => {
      database.close();
      reject(transaction.error);
    };
  });
}

export async function clearHistories(): Promise<void> {
  const database = await openDatabase();

  return new Promise((resolve, reject) => {
    const transaction = database.transaction(HISTORY_STORE, "readwrite");

    transaction.objectStore(HISTORY_STORE).clear();

    transaction.oncomplete = () => {
      database.close();
      resolve();
    };

    transaction.onerror = () => {
      database.close();
      reject(transaction.error);
    };
  });
}

export type MessageHandler = (message: Uint8Array) => void;

function defaultWebSocketUrl(): string {
  if (typeof window === "undefined") {
    return "ws://localhost:8000/ws";
  }

  const protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
  return `${protocol}//${window.location.host}/ws`;
}

export class Bridge {
  private _socket: WebSocket | null = null;
  private readonly _messageHandlers: Set<MessageHandler> = new Set();
  private static s_instance: Bridge;

  private readonly _url: string;
  private readonly _reconnectDelay = 1000;
  private _reconnectTimeout: number | null = null;
  private _closed = false;

  public constructor(url: string = defaultWebSocketUrl()) {
    Bridge.s_instance = this;
    this._url = url;

    this.connect();
  }

  private connect(): void {
    if (this._closed) {
      return;
    }

    // Don't create another socket if we're already connected or connecting.
    if (
      this._socket?.readyState === WebSocket.OPEN ||
      this._socket?.readyState === WebSocket.CONNECTING
    ) {
      return;
    }

    console.log("Connecting to Arduino bridge...");

    const socket = new WebSocket(this._url);
    socket.binaryType = "arraybuffer";

    this._socket = socket;

    socket.onopen = () => {
      console.log("Connected to Arduino bridge");
    };

    socket.onclose = () => {
      console.log("Disconnected from Arduino bridge");

      this._socket = null;
      this.scheduleReconnect();
    };

    socket.onerror = (error) => {
      console.error("Arduino bridge WebSocket error:", error);

      // The close event normally follows an error, so reconnecting
      // here would create duplicate connection attempts.
    };

    socket.onmessage = (event: MessageEvent) => {
      this.handleMessage(event.data);
    };
  }

  private scheduleReconnect(): void {
    if (this._closed || this._reconnectTimeout !== null) {
      return;
    }

    this._reconnectTimeout = window.setTimeout(() => {
      this._reconnectTimeout = null;
      this.connect();
    }, this._reconnectDelay);
  }

  public send(message: Uint8Array): void {
    if (message.length !== 7) {
      throw new Error(`Message must be exactly 7 bytes, got ${message.length}`);
    }

    if (!this.isConnected()) {
      throw new Error("Arduino bridge is not connected");
    }

    const buffer = new ArrayBuffer(message.byteLength);
    new Uint8Array(buffer).set(message);

    this._socket!.send(buffer);
  }

  public onMessage(handler: MessageHandler): () => void {
    this._messageHandlers.add(handler);

    return () => {
      this._messageHandlers.delete(handler);
    };
  }

  public isConnected(): boolean {
    return this._socket?.readyState === WebSocket.OPEN;
  }

  private handleMessage(data: unknown): void {
    if (!(data instanceof ArrayBuffer)) {
      console.warn("Ignoring non-binary WebSocket message");
      return;
    }

    const message = new Uint8Array(data);

    if (message.length !== 7) {
      console.warn(`Ignoring invalid message with ${message.length} bytes`);
      return;
    }

    for (const handler of this._messageHandlers) {
      handler(message);
    }
  }

  public close(): void {
    this._closed = true;

    if (this._reconnectTimeout !== null) {
      window.clearTimeout(this._reconnectTimeout);
      this._reconnectTimeout = null;
    }

    this._socket?.close();
    this._socket = null;
  }

  public static getInstance(): Bridge {
    if (!Bridge.s_instance) {
      return new Bridge();
    }
    return Bridge.s_instance;
  }
}

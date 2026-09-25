export type MessageHandler = (message: Uint8Array) => void;

export class Bridge {
  private readonly _socket: WebSocket;
  private readonly _messageHandlers: Set<MessageHandler> = new Set();
  private static s_instance: Bridge;

  public constructor(url: string = "ws://localhost:8765") {
    Bridge.s_instance = this;

    this._socket = new WebSocket(url);
    this._socket.binaryType = "arraybuffer";

    this._socket.onopen = () => {
      console.log("Connected to Arduino bridge");
    };

    this._socket.onclose = () => {
      console.log("Disconnected from Arduino bridge");
    };

    this._socket.onerror = (error) => {
      console.error("Arduino bridge WebSocket error:", error);
    };

    this._socket.onmessage = (event: MessageEvent) => {
      this.handleMessage(event.data);
    };
  }

  public send(message: Uint8Array): void {
    if (message.length !== 7) {
      throw new Error(`Message must be exactly 7 bytes, got ${message.length}`);
    }

    if (this._socket.readyState !== WebSocket.OPEN) {
      throw new Error("Arduino bridge is not connected");
    }

    this._socket.send(message);
  }

  public onMessage(handler: MessageHandler): () => void {
    this._messageHandlers.add(handler);

    return () => {
      this._messageHandlers.delete(handler);
    };
  }

  public isConnected(): boolean {
    return this._socket.readyState === WebSocket.OPEN;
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

  public static getInstance(): Bridge {
    return Bridge.s_instance;
  }
}

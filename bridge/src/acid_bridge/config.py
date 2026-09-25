from dataclasses import dataclass


@dataclass
class BridgeConfig:
    messageSize: int = 7
    baudRate: int = 115200

    websocketHost: str = "0.0.0.0"
    websocketPort: int = 8765

    serialReadTimeout: float = 0.25
    discoveryInterval: float = 2.0

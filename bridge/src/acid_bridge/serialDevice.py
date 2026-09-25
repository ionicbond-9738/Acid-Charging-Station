import asyncio

import serial

from .config import BridgeConfig


class SerialDevice:
    def __init__(
        self,
        port: str,
        config: BridgeConfig,
    ) -> None:
        self.port = port
        self.config = config

        self.connection = serial.Serial(
            port=port,
            baudrate=config.baudRate,
            timeout=config.serialReadTimeout,
        )

        self.arduinoId: int | None = None

    @property
    def isOpen(self) -> bool:
        return self.connection.is_open

    async def readMessage(self) -> bytes:
        data = bytearray()

        while len(data) < self.config.messageSize:
            remaining = self.config.messageSize - len(data)

            chunk = await asyncio.to_thread(
                self.connection.read,
                remaining,
            )

            if not chunk:
                raise ConnectionError(f"Serial connection lost: {self.port}")

            data.extend(chunk)

        return bytes(data)

    async def writeMessage(
        self,
        message: bytes,
    ) -> None:
        if len(message) != self.config.messageSize:
            raise ValueError(
                f"Expected {self.config.messageSize} bytes, got {len(message)}"
            )

        await asyncio.to_thread(
            self.connection.write,
            message,
        )

    def close(self) -> None:
        if self.connection.is_open:
            self.connection.close()

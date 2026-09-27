import asyncio
import logging

import serial

from .config import BridgeConfig

logger = logging.getLogger(__name__)


class SerialDevice:
    HEADER = 0xFF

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
        # Read until packet header.
        while True:
            header = await asyncio.to_thread(
                self.connection.read,
                1,
            )

            if not header:
                if not self.connection.is_open:
                    raise ConnectionError(
                        f"Serial connection closed: {self.port}"
                    )
                continue

            if header[0] == self.HEADER:
                break

        # Read the 7-byte payload.
        data = bytearray()

        while len(data) < self.config.messageSize:
            remaining = self.config.messageSize - len(data)

            chunk = await asyncio.to_thread(
                self.connection.read,
                remaining,
            )

            if chunk:
                data.extend(chunk)
                continue

            if not self.connection.is_open:
                raise ConnectionError(
                    f"Serial connection closed: {self.port}"
                )

        return bytes(data)



    async def writeMessage(
        self,
        message: bytes,
    ) -> None:
        if len(message) != self.config.messageSize:
            raise ValueError(
                f"Expected {self.config.messageSize} bytes, got {len(message)}"
            )

        packet = bytes([self.HEADER]) + message

        await asyncio.to_thread(
            self.connection.write,
            packet,
        )

    def close(self) -> None:
        if self.connection.is_open:
            self.connection.close()

import asyncio
import logging

import serial
import serial.tools.list_ports

from .config import BridgeConfig
from .serialDevice import SerialDevice

logger = logging.getLogger(__name__)


class SerialManager:
    def __init__(
        self,
        config: BridgeConfig,
    ) -> None:
        self.config = config

        self.devices: dict[str, SerialDevice] = {}
        self.arduinoDevices: dict[int, SerialDevice] = {}

        self._lock = asyncio.Lock()

    def findPorts(self) -> list[str]:
        return [port.device for port in serial.tools.list_ports.comports()]

    async def discoverDevices(self) -> None:
        availablePorts = set(self.findPorts())

        async with self._lock:
            knownPorts = set(self.devices.keys())

        newPorts = availablePorts - knownPorts

        for port in newPorts:
            await self.addDevice(port)

    async def addDevice(
        self,
        port: str,
    ) -> SerialDevice | None:
        try:
            logger.info(
                "Opening serial port: %s",
                port,
            )

            device = SerialDevice(
                port=port,
                config=self.config,
            )

            async with self._lock:
                self.devices[port] = device

            logger.info(
                "Serial port connected: %s",
                port,
            )

            return device

        except (
            serial.SerialException,
            OSError,
        ) as error:
            logger.debug(
                "Could not open %s: %s",
                port,
                error,
            )

            return None

    async def registerArduino(
        self,
        device: SerialDevice,
        arduinoId: int,
    ) -> bool:
        async with self._lock:
            existingDevice = self.arduinoDevices.get(arduinoId)

            if existingDevice is not None and existingDevice is not device:
                logger.warning(
                    "Arduino %d is already connected through %s",
                    arduinoId,
                    existingDevice.port,
                )

                return False

            device.arduinoId = arduinoId
            self.arduinoDevices[arduinoId] = device

        logger.info(
            "Arduino %d -> %s",
            arduinoId,
            device.port,
        )

        return True

    async def getArduino(
        self,
        arduinoId: int,
    ) -> SerialDevice | None:
        async with self._lock:
            return self.arduinoDevices.get(arduinoId)

    async def getDevices(self) -> list[SerialDevice]:
        async with self._lock:
            return list(self.devices.values())

    async def removeDevice(
        self,
        device: SerialDevice,
    ) -> None:
        async with self._lock:
            self.devices.pop(device.port, None)

            if device.arduinoId is not None:
                currentDevice = self.arduinoDevices.get(device.arduinoId)

                if currentDevice is device:
                    self.arduinoDevices.pop(
                        device.arduinoId,
                        None,
                    )

        device.close()

        logger.info(
            "Removed serial device: %s",
            device.port,
        )

    async def closeAll(self) -> None:
        for device in await self.getDevices():
            await self.removeDevice(device)

    async def discoveryLoop(self) -> None:
        while True:
            try:
                await self.discoverDevices()

            except Exception:
                logger.exception("Error during serial discovery")

            await asyncio.sleep(self.config.discoveryInterval)

import asyncio
import logging

from .config import BridgeConfig
from .serialDevice import SerialDevice
from .serialManager import SerialManager
from .websocketServer import WebSocketServer

logger = logging.getLogger(__name__)


class ArduinoBridge:
    def __init__(
        self,
        config: BridgeConfig,
    ) -> None:
        self.config = config

        self.serialManager = SerialManager(config)

        self.websocketServer = WebSocketServer(
            host=config.websocketHost,
            port=config.websocketPort,
            messageHandler=self.handleWebSocketMessage,
        )

        self.deviceTasks: dict[
            str,
            asyncio.Task[None],
        ] = {}

    async def start(self) -> None:
        await self.serialManager.discoverDevices()

        await asyncio.gather(
            self.serialManager.discoveryLoop(),
            self.websocketServer.start(),
            self.monitorDevices(),
        )

    async def monitorDevices(self) -> None:
        while True:
            devices = await self.serialManager.getDevices()

            for device in devices:
                if device.port not in self.deviceTasks:
                    self.deviceTasks[device.port] = asyncio.create_task(
                        self.readDevice(device)
                    )

            finishedPorts: list[str] = []

            for port, task in self.deviceTasks.items():
                if task.done():
                    finishedPorts.append(port)

            for port in finishedPorts:
                task = self.deviceTasks.pop(port)

                try:
                    task.result()

                except Exception as error:  # noqa: BLE001
                    logger.debug(
                        "Reader %s stopped: %s",
                        port,
                        error,
                    )

                devices = await self.serialManager.getDevices()

                device = next(
                    (device for device in devices if device.port == port),
                    None,
                )

                if device is not None:
                    await self.serialManager.removeDevice(device)

            await asyncio.sleep(0.1)

    async def readDevice(
        self,
        device: SerialDevice,
    ) -> None:
        logger.info(
            "Started reader: %s",
            device.port,
        )

        while True:
            try:
                message = await device.readMessage()

                arduinoId = message[0]

                if device.arduinoId is None:
                    registered = await self.serialManager.registerArduino(
                        device,
                        arduinoId,
                    )

                    if not registered:
                        return

                elif device.arduinoId != arduinoId:
                    logger.warning(
                        "Unexpected Arduino ID on %s: expected %d, received %d",
                        device.port,
                        device.arduinoId,
                        arduinoId,
                    )

                    continue

                logger.debug(
                    "Arduino %d -> Web: %s",
                    arduinoId,
                    message.hex(" "),
                )

                await self.websocketServer.broadcast(message)

            except (
                ConnectionError,
                OSError,
            ) as error:
                logger.info(
                    "Connection lost: %s: %s",
                    device.port,
                    error,
                )

                return

            except Exception:
                logger.exception(
                    "Error reading %s",
                    device.port,
                )

                return

    async def handleWebSocketMessage(
        self,
        message: bytes,
    ) -> None:
        if len(message) != self.config.messageSize:
            logger.warning(
                "Invalid WebSocket message size: %d",
                len(message),
            )

            return

        arduinoId = message[0]

        device = await self.serialManager.getArduino(arduinoId)

        if device is None:
            logger.warning(
                "Arduino %d is not connected",
                arduinoId,
            )

            return

        logger.debug(
            "Web -> Arduino %d: %s",
            arduinoId,
            message.hex(" "),
        )

        try:
            await device.writeMessage(message)

        except (
            ConnectionError,
            OSError,
        ) as error:
            logger.warning(
                "Failed to write to Arduino %d: %s",
                arduinoId,
                error,
            )

            await self.serialManager.removeDevice(device)

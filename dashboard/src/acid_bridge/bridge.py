import asyncio
import logging

from .config import BridgeConfig
from .serialDevice import SerialDevice
from .serialManager import SerialManager
from .websocketServer import WebSocketBroadcaster, WebSocketServer

logger = logging.getLogger(__name__)


class ArduinoBridge:
    def __init__(
        self,
        config: BridgeConfig,
        webSocketServer: WebSocketBroadcaster | None = None,
    ) -> None:
        self.config = config

        self.serialManager = SerialManager(config)

        self.websocketServer: WebSocketBroadcaster = (
            webSocketServer
            or WebSocketServer(
                host=config.websocketHost,
                port=config.websocketPort,
                messageHandler=self.handleWebSocketMessage,
            )
        )

        self.deviceTasks: dict[str, asyncio.Task[None]] = {}

    async def start(self) -> None:
        logger.info("Starting Arduino bridge")

        await self.serialManager.discoverDevices()

        try:
            await asyncio.gather(
                self.serialManager.discoveryLoop(),
                self.websocketServer.start(),
                self.monitorDevices(),
            )
        finally:
            await self.close()

    async def close(self) -> None:
        tasks = list(self.deviceTasks.values())
        self.deviceTasks.clear()

        for task in tasks:
            task.cancel()

        if tasks:
            await asyncio.gather(*tasks, return_exceptions=True)

        await self.serialManager.closeAll()

    async def monitorDevices(self) -> None:
        while True:
            try:
                devices = await self.serialManager.getDevices()

                # Start a reader for every device that doesn't already
                # have one.
                for device in devices:
                    if device.port not in self.deviceTasks:
                        logger.info(
                            "Creating reader for %s",
                            device.port,
                        )

                        self.deviceTasks[device.port] = asyncio.create_task(
                            self.readDevice(device),
                            name=f"reader-{device.port}",
                        )

                # Check for readers that have stopped.
                finished_ports: list[str] = []

                for port, task in list(self.deviceTasks.items()):
                    if task.done():
                        finished_ports.append(port)

                for port in finished_ports:
                    task = self.deviceTasks.pop(port)

                    try:
                        task.result()

                    except asyncio.CancelledError:
                        logger.info(
                            "Reader %s was cancelled",
                            port,
                        )

                    except Exception:
                        logger.exception(
                            "Reader %s stopped unexpectedly",
                            port,
                        )

                    # Remove the device only if it still exists.
                    devices = await self.serialManager.getDevices()

                    device = next(
                        (device for device in devices if device.port == port),
                        None,
                    )

                    if device is not None:
                        logger.info(
                            "Removing device %s",
                            port,
                        )

                        await self.serialManager.removeDevice(device)

            except asyncio.CancelledError:
                raise

            except Exception:
                logger.exception("Error in device monitor")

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

                # Prevent message[1] from throwing IndexError.
                if not message:
                    logger.warning(
                        "Empty message received from %s",
                        device.port,
                    )
                    continue

                logger.debug(
                    "Serial %s -> Bridge: %s",
                    device.port,
                    message.hex(" "),
                )

                # Validate message length.
                if len(message) != self.config.messageSize:
                    logger.warning(
                        "Invalid message from %s: expected %d bytes, received %d: %s",
                        device.port,
                        self.config.messageSize,
                        len(message),
                        message.hex(" "),
                    )
                    continue

                arduino_id = message[1]

                # Register the Arduino the first time we receive a message.
                if device.arduinoId is None:
                    logger.info(
                        "Registering Arduino %d on %s",
                        arduino_id,
                        device.port,
                    )

                    registered = await self.serialManager.registerArduino(
                        device,
                        arduino_id,
                    )

                    if not registered:
                        logger.warning(
                            "Could not register Arduino %d on %s",
                            arduino_id,
                            device.port,
                        )

                        # Do not treat this as a serial connection failure.
                        # Wait for another message instead.
                        continue

                    logger.info(
                        "Arduino %d registered on %s",
                        arduino_id,
                        device.port,
                    )

                elif device.arduinoId != arduino_id:
                    logger.warning(
                        "Unexpected Arduino ID on %s: expected %d, received %d",
                        device.port,
                        device.arduinoId,
                        arduino_id,
                    )

                    continue

                logger.debug(
                    "Arduino %d -> Web: %s",
                    arduino_id,
                    message.hex(" "),
                )

                await self.websocketServer.broadcast(message)

            except (
                ConnectionError,
                OSError,
            ) as error:
                logger.warning(
                    "Connection lost: %s: %s",
                    device.port,
                    error,
                )

                return

            except asyncio.CancelledError:
                logger.info(
                    "Reader cancelled: %s",
                    device.port,
                )
                raise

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
                "Invalid WebSocket message size: expected %d, received %d",
                self.config.messageSize,
                len(message),
            )

            return

        arduino_id = message[1]

        device = await self.serialManager.getArduino(arduino_id)

        if device is None:
            logger.warning(
                "Arduino %d is not connected",
                arduino_id,
            )

            return

        logger.debug(
            "Web -> Arduino %d: %s",
            arduino_id,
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
                arduino_id,
                error,
            )

            await self.serialManager.removeDevice(device)

        except Exception:
            logger.exception(
                "Unexpected error writing to Arduino %d",
                arduino_id,
            )

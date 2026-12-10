import asyncio
import logging
from collections.abc import Awaitable, Callable
from typing import Protocol, runtime_checkable

from websockets.asyncio.server import (
    ServerConnection,
    serve,
)
from websockets.exceptions import ConnectionClosed

logger = logging.getLogger(__name__)


MessageHandler = Callable[
    [bytes],
    Awaitable[None],
]


@runtime_checkable
class WebSocketBroadcaster(Protocol):
    async def start(self) -> None: ...

    async def broadcast(self, message: bytes) -> None: ...


class WebSocketServer:
    def __init__(
        self,
        host: str,
        port: int,
        messageHandler: MessageHandler,
    ) -> None:
        self.host = host
        self.port = port
        self.messageHandler = messageHandler

        self.clients: set[ServerConnection] = set()

    async def start(self) -> None:
        async with serve(
            self.handleClient,
            self.host,
            self.port,
        ):
            logger.info(
                "WebSocket server listening on ws://%s:%d",
                self.host,
                self.port,
            )

            await asyncio.Future()

    async def handleClient(
        self,
        client: ServerConnection,
    ) -> None:
        self.clients.add(client)

        logger.info(
            "Web client connected. Clients: %d",
            len(self.clients),
        )

        try:
            async for message in client:
                if not isinstance(message, bytes):
                    logger.warning("Ignoring non-binary WebSocket message")
                    continue

                await self.messageHandler(message)

        except ConnectionClosed:
            pass

        except Exception:
            logger.exception("WebSocket client error")

        finally:
            self.clients.discard(client)

            logger.info(
                "Web client disconnected. Clients: %d",
                len(self.clients),
            )

    async def broadcast(
        self,
        message: bytes,
    ) -> None:
        if not self.clients:
            return

        results = await asyncio.gather(
            *(client.send(message) for client in self.clients),
            return_exceptions=True,
        )

        for result in results:
            if isinstance(result, Exception):
                logger.debug(
                    "WebSocket send failed: %s",
                    result,
                )

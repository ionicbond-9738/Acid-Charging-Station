"""Single-process dashboard server.

The built Vite site and the Arduino bridge WebSocket share one aiohttp
instance, so installing the Python package gives you one command that serves
the entire application.
"""

from __future__ import annotations

import argparse
import asyncio
import logging
from contextlib import suppress
from pathlib import Path

from aiohttp import web

from acid_bridge.bridge import ArduinoBridge
from acid_bridge.config import BridgeConfig

HOST = "0.0.0.0"
PORT = 8000
WS_PATH = "/ws"

APP_BRIDGE = "acid.bridge"
APP_BRIDGE_TASK = "acid.bridge_task"
APP_FRONTEND = "acid.frontend"
APP_HUB = "acid.websocket_hub"

logger = logging.getLogger(__name__)


def configureLogging() -> None:
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    )


class WebClientHub:
    """Fan-out adapter that lets the bridge use aiohttp's WebSocket route."""

    def __init__(self) -> None:
        self.clients: set[web.WebSocketResponse] = set()

    async def start(self) -> None:
        """The aiohttp app owns the socket, so there is nothing to start."""

    async def broadcast(self, message: bytes) -> None:
        if not self.clients:
            return

        results = await asyncio.gather(
            *(client.send_bytes(message) for client in tuple(self.clients)),
            return_exceptions=True,
        )

        for result in results:
            if isinstance(result, Exception):
                logger.debug("WebSocket send failed: %s", result)

    def add(self, client: web.WebSocketResponse) -> None:
        self.clients.add(client)
        logger.info("Web client connected. Clients: %d", len(self.clients))

    def remove(self, client: web.WebSocketResponse) -> None:
        self.clients.discard(client)
        logger.info("Web client disconnected. Clients: %d", len(self.clients))


def packagedFrontend() -> Path:
    frontend = Path(__file__).with_name("frontend")

    if not (frontend / "index.html").is_file():
        raise RuntimeError(
            "Bundled frontend is missing. Run `python package.py` in the "
            "dashboard directory before installing the package."
        )

    return frontend


async def serveFrontend(request: web.Request) -> web.StreamResponse:
    frontend: Path = request.app[APP_FRONTEND]
    root = frontend.resolve()
    candidate = (root / request.match_info.get("tail", "")).resolve()

    try:
        candidate.relative_to(root)
    except ValueError as error:
        raise web.HTTPForbidden() from error

    # Unknown paths fall back to index.html so client-side routing works.
    if not candidate.is_file():
        candidate = root / "index.html"

    if not candidate.is_file():
        raise web.HTTPNotFound(text="Bundled frontend is missing")

    return web.FileResponse(candidate)


async def handleWebSocket(request: web.Request) -> web.WebSocketResponse:
    client = web.WebSocketResponse()
    await client.prepare(request)

    hub: WebClientHub = request.app[APP_HUB]
    bridge: ArduinoBridge = request.app[APP_BRIDGE]

    hub.add(client)

    try:
        async for message in client:
            if message.type == web.WSMsgType.BINARY:
                await bridge.handleWebSocketMessage(message.data)

            elif message.type == web.WSMsgType.TEXT:
                logger.warning("Ignoring non-binary WebSocket message")

            elif message.type == web.WSMsgType.ERROR:
                logger.warning(
                    "WebSocket client error: %s",
                    client.exception(),
                )

    finally:
        hub.remove(client)

    return client


async def startBridge(app: web.Application) -> None:
    bridge: ArduinoBridge = app[APP_BRIDGE]
    app[APP_BRIDGE_TASK] = asyncio.create_task(
        bridge.start(),
        name="acid-bridge",
    )


async def stopBridge(app: web.Application) -> None:
    task = app.pop(APP_BRIDGE_TASK, None)

    if task is None:
        return

    task.cancel()

    with suppress(asyncio.CancelledError):
        await task


def createApplication(
    frontend: Path | None = None,
    config: BridgeConfig | None = None,
) -> web.Application:
    hub = WebClientHub()
    bridge = ArduinoBridge(
        config or BridgeConfig(),
        webSocketServer=hub,
    )

    app = web.Application()
    app[APP_FRONTEND] = (frontend or packagedFrontend()).resolve()
    app[APP_HUB] = hub
    app[APP_BRIDGE] = bridge

    app.router.add_get(WS_PATH, handleWebSocket)
    app.router.add_get("/{tail:.*}", serveFrontend)

    app.on_startup.append(startBridge)
    app.on_cleanup.append(stopBridge)

    return app


def parseArguments(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="ACID charging station")

    parser.add_argument(
        "--host",
        default=HOST,
        help="interface to bind (default: %(default)s)",
    )
    parser.add_argument(
        "--port",
        type=int,
        default=PORT,
        help="HTTP and WebSocket port (default: %(default)s)",
    )
    parser.add_argument(
        "--frontend",
        type=Path,
        help="serve a frontend directory instead of the bundled one",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=BridgeConfig().baudRate,
        help="serial baud rate (default: %(default)s)",
    )
    parser.add_argument(
        "--headless",
        action="store_true",
        help="run only the legacy standalone bridge without the dashboard",
    )

    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> None:
    configureLogging()

    arguments = parseArguments(argv)
    config = BridgeConfig(baudRate=arguments.baud)

    if arguments.headless:
        logger.info(
            "ACID bridge running at ws://%s:%d",
            config.websocketHost,
            config.websocketPort,
        )
        asyncio.run(ArduinoBridge(config).start())
        return

    frontend = (
        arguments.frontend.resolve()
        if arguments.frontend is not None
        else packagedFrontend()
    )

    logger.info(
        "ACID dashboard running at http://%s:%d",
        arguments.host,
        arguments.port,
    )

    web.run_app(
        createApplication(frontend, config),
        host=arguments.host,
        port=arguments.port,
    )


if __name__ == "__main__":
    main()

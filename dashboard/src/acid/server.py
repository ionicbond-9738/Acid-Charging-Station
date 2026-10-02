import argparse
import asyncio
import logging
import threading
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from acid_bridge.bridge import ArduinoBridge
from acid_bridge.config import BridgeConfig

HOST = "0.0.0.0"
PORT = 8000

logger = logging.getLogger(__name__)


def configureLogging() -> None:
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    )


def runBridge() -> None:
    config = BridgeConfig()
    bridge = ArduinoBridge(config)

    asyncio.run(bridge.start())


def startBridge() -> threading.Thread:
    thread = threading.Thread(
        target=runBridge,
        name="acid-bridge",
        daemon=False,
    )
    thread.start()

    return thread


def createServer(frontend: Path) -> ThreadingHTTPServer:
    if not frontend.is_dir():
        raise RuntimeError(f"Frontend directory not found: {frontend}")

    def createHandler(*args, **kwargs) -> SimpleHTTPRequestHandler:
        return SimpleHTTPRequestHandler(
            *args,
            directory=str(frontend),
            **kwargs,
        )

    return ThreadingHTTPServer(
        (HOST, PORT),
        createHandler,
    )


def runServer(server: ThreadingHTTPServer) -> None:
    print(f"ACID dashboard running at http://localhost:{PORT}")

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        logger.info("Stopping dashboard...")
    finally:
        server.server_close()


def parseArguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="ACID charging station",
    )

    parser.add_argument(
        "--headless",
        action="store_true",
        help="Run only the bridge without the web dashboard",
    )
    parser.add_argument("--port")

    return parser.parse_args()


def main() -> None:
    configureLogging()

    arguments = parseArguments()

    if arguments.headless:
        print("ACID bridge running in headless mode")

        try:
            runBridge()
        except KeyboardInterrupt:
            logger.info("Stopping bridge...")

        return

    bridgeThread = startBridge()

    frontend = Path(__file__).parent / "frontend"
    server = createServer(frontend)

    try:
        runServer(server)
    finally:
        bridgeThread.join()


if __name__ == "__main__":
    main()

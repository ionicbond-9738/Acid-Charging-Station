import asyncio
import logging
import threading
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from acid_bridge.bridge import ArduinoBridge
from acid_bridge.config import BridgeConfig


def runBridge() -> None:
    logging.basicConfig(
        level=logging.INFO,
        format="%(asctime)s [%(levelname)s] %(name)s: %(message)s",
    )

    config = BridgeConfig()
    bridge = ArduinoBridge(config)

    asyncio.run(bridge.start())


def main() -> None:
    frontend = Path(__file__).parent / "frontend"

    if not frontend.is_dir():
        raise RuntimeError(f"Frontend directory not found: {frontend}")

    # Run the bridge in the background
    bridge_thread = threading.Thread(
        target=runBridge,
        name="acid-bridge",
        daemon=True,
    )
    bridge_thread.start()

    # Run the UI in the main thread
    server = ThreadingHTTPServer(
        ("0.0.0.0", 8000),
        lambda *args, **kwargs: SimpleHTTPRequestHandler(
            *args,
            directory=str(frontend),
            **kwargs,
        ),
    )

    print("ACID dashboard running at http://localhost:8000")

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopping...")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()

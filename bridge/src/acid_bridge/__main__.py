import asyncio
import logging

from .bridge import ArduinoBridge
from .config import BridgeConfig


def main() -> None:
    logging.basicConfig(
        level=logging.INFO,
        format=("%(asctime)s [%(levelname)s] %(name)s: %(message)s"),
    )

    config = BridgeConfig()

    bridge = ArduinoBridge(config)

    asyncio.run(bridge.start())


if __name__ == "__main__":
    main()

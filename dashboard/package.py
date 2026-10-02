import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).parent
FRONTEND = ROOT / "frontend"
DIST = FRONTEND / "dist"
PACKAGE_FRONTEND = ROOT / "src" / "acid" / "frontend"


def main() -> None:
    # Build React
    subprocess.run(
        ["npm", "run", "build"],
        cwd=FRONTEND,
        check=True,
    )

    # Remove old packaged frontend
    if PACKAGE_FRONTEND.exists():
        shutil.rmtree(PACKAGE_FRONTEND)

    # Copy Vite dist into the Python package
    shutil.copytree(DIST, PACKAGE_FRONTEND)

    print(f"Copied frontend to {PACKAGE_FRONTEND}")


if __name__ == "__main__":
    main()

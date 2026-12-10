"""Build the React dashboard and embed it in the ``acid`` Python package."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
FRONTEND = ROOT / "frontend"
DIST = FRONTEND / "dist"
PACKAGE_FRONTEND = ROOT / "src" / "acid" / "frontend"


def buildFrontend() -> None:
    npm = shutil.which("npm") or shutil.which("npm.cmd")

    if npm is None:
        raise RuntimeError("npm was not found on PATH")

    subprocess.run(
        [npm, "run", "build"],
        cwd=FRONTEND,
        check=True,
    )


def snapshot(root: Path) -> dict[str, bytes]:
    return {
        path.relative_to(root).as_posix(): path.read_bytes()
        for path in root.rglob("*")
        if path.is_file()
    }


def syncFrontend() -> None:
    if not DIST.is_dir():
        raise RuntimeError(f"Frontend build output not found: {DIST}")

    if PACKAGE_FRONTEND.exists():
        shutil.rmtree(PACKAGE_FRONTEND)

    shutil.copytree(DIST, PACKAGE_FRONTEND)
    print(f"Copied frontend to {PACKAGE_FRONTEND}")


def checkFrontend() -> None:
    expected = snapshot(DIST)
    actual = snapshot(PACKAGE_FRONTEND)

    if expected == actual:
        print("Packaged frontend is up to date")
        return

    missing = sorted(expected.keys() - actual.keys())
    extra = sorted(actual.keys() - expected.keys())
    changed = sorted(
        name
        for name in expected.keys() & actual.keys()
        if expected[name] != actual[name]
    )

    for label, names in (
        ("missing", missing),
        ("stale", extra),
        ("changed", changed),
    ):
        if names:
            print(f"{label}: {', '.join(names)}")

    raise SystemExit(
        "Packaged frontend is stale. Run `python package.py` and commit the result."
    )


def buildWheel() -> None:
    # setuptools reuses build/lib between runs, which can leak stale hashed
    # frontend assets into the wheel after a rebuild.
    for generated in (ROOT / "build", ROOT / "dist"):
        if generated.exists():
            shutil.rmtree(generated)

    subprocess.run(
        [sys.executable, "-m", "build", "--wheel"],
        cwd=ROOT,
        check=True,
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check",
        action="store_true",
        help="build the frontend and verify the packaged copy matches it",
    )
    parser.add_argument(
        "--skip-build",
        action="store_true",
        help="use the existing frontend/dist directory",
    )
    parser.add_argument(
        "--wheel",
        action="store_true",
        help="build a wheel after syncing the packaged frontend",
    )
    arguments = parser.parse_args()

    if not arguments.skip_build:
        buildFrontend()

    if arguments.check:
        checkFrontend()
        return

    syncFrontend()

    if arguments.wheel:
        buildWheel()


if __name__ == "__main__":
    main()

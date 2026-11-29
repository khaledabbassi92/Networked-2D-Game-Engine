"""Configure and build the project through CMake; never launches the game implicitly."""
from __future__ import annotations
import argparse
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", choices=("Debug", "Release"), default="Debug")
    parser.add_argument("--run", action="store_true", help="launch the client after a successful Windows build")
    args = parser.parse_args()
    cmake = shutil.which("cmake")
    if not cmake:
        parser.error("CMake was not found on PATH")
    build_dir = ROOT / "build" / args.config.lower()
    commands = [
        [cmake, "-S", str(ROOT), "-B", str(build_dir), f"-DCMAKE_BUILD_TYPE={args.config}"],
        [cmake, "--build", str(build_dir), "--config", args.config, "--parallel"],
        [cmake, "--build", str(build_dir), "--target", "spatial_grid_tests", "--config", args.config],
        [cmake, "--build", str(build_dir), "--target", "test", "--config", args.config],
    ]
    for command in commands:
        result = subprocess.run(command, cwd=ROOT)
        if result.returncode:
            return result.returncode
    if args.run:
        executable = build_dir / ("networked_2d_game.exe" if __import__('os').name == 'nt' else "networked_2d_game")
        if not executable.exists():
            raise SystemExit("Client executable was not produced (the desktop client is Windows-only at present).")
        return subprocess.run([str(executable)], cwd=executable.parent).returncode
    return 0

if __name__ == "__main__":
    raise SystemExit(main())

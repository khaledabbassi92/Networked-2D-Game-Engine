# Networked 2D Game Engine

A C++17 2D game prototype built with SDL3, OpenGL and Dear ImGui, with a small Python TCP/UDP development server.

## Project layout

```text
engine/                 Engine headers and implementation
  include/engine/       Public engine interfaces
  src/                  Core, world, rendering, assets and networking
game/src/               Game application entry point
server/                 Python TCP/UDP development server
assets/                 Player and world textures
config/                 Animation and world JSON configuration
libraries/              Bundled SDL3 runtime/import library and JSON header
examples/               Small standalone engine examples
tests/                  C++ and Python automated tests
docs/                   Architecture and protocol notes
scripts/                Developer build helpers
.github/workflows/      Continuous integration
```

## Requirements

- CMake 3.21 or newer
- C++17 compiler
- Python 3.10 or newer (server and tests)
- Windows + MinGW-w64 for the current desktop client
- Internet access on the first Windows CMake configure, to fetch Dear ImGui

The SDL3 MinGW import library and runtime DLL are included under `libraries/SDL3`. Dear ImGui is fetched and pinned by CMake. The spatial-grid component and its tests build on Linux, macOS and Windows; the current desktop client still uses WinSock and is therefore Windows-only.

## Build and test

### Portable tests (Linux/macOS/Windows)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python -m unittest discover -s tests/python -v
```

### Windows desktop client (MinGW-w64)

Open an MSYS2 MINGW64 terminal with the MinGW-w64 toolchain, CMake and Ninja installed:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Run `build/networked_2d_game.exe` from the build directory so the copied `config/` and `assets/` directories are found. The build does not launch the game automatically.

A helper is also available:

```bash
python scripts/build.py --config Release
python scripts/build.py --config Release --run
```

## Start the development server

```bash
python -m server.server --host 127.0.0.1
```

Default endpoints:

- TCP `127.0.0.1:4444` — length-prefixed login payloads
- UDP `127.0.0.1:4445` — fixed-size player position updates

Use `--host 0.0.0.0` only when you intentionally want other machines on your network to reach the server. This server is a development transport example, not a production authentication service: it does not authenticate accounts, persist users, encrypt traffic or implement authoritative game state.

## Controls

- `W`, `A`, `S`, `D` or arrow keys: move
- `Escape`: return to the login state

## Current scope and limitations

This repository is an evolving prototype, not a production-ready MMO engine. The Windows desktop client and its complete SDL3/ImGui/OpenGL dependency chain must be built and exercised on a Windows MinGW environment. The automated portable test suite currently covers the spatial grid and the Python wire-protocol parser; it does not claim to validate rendering, gameplay, live multiplayer synchronization or security.

See [docs/architecture.md](docs/architecture.md) and [docs/network-protocol.md](docs/network-protocol.md) before extending subsystems.

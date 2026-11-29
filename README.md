# Networked 2D Game Engine

A C++17 2D game prototype built with SDL3, OpenGL and Dear ImGui, with a Python TCP/UDP development server.

The project currently demonstrates a desktop game client, sprite animation, static world assets, camera tracking, player movement, a basic login flow, network transport experiments and a spatial-partitioning prototype.

> **Project status:** prototype / active development. The current networking server is suitable for local development and protocol testing, not public production deployment.

## Features

- SDL3 window and event loop
- OpenGL sprite and sprite-sheet rendering
- Camera follow and keyboard movement
- JSON-driven world assets and animation clips
- Dear ImGui login and debug HUD
- TCP login framing and UDP player-position packets
- Python development server with multiple TCP clients
- Spatial hashing prototype for world assets

## Repository layout

```text
game/                    C++ game client and engine systems
server/                  Python TCP/UDP development server
engine/include/           Reusable engine headers
tools/                    Standalone development tools
tests/python/             Server protocol and integration tests
assets/                   Player and world textures
libraries/SDL3/           SDL3 headers and MinGW runtime/import library
libraries/json/           nlohmann/json single header
docs/                      Architecture and protocol notes
.github/workflows/         Continuous integration
```

## Requirements

### Python server and tests

- Python 3.10 or newer
- No third-party Python packages required

### Spatial partitioning tool

- CMake 3.20+
- C++17 compiler
- Ninja or another supported CMake generator

### Windows game client

- Windows 10/11
- MSYS2 MinGW64 toolchain
- CMake 3.20+
- Git (CMake downloads Dear ImGui during configuration)
- OpenGL-capable graphics driver

The checked-in SDL3 import library is for MinGW. The game client currently uses Winsock and is therefore Windows-specific. The spatial tool and Python server can run cross-platform.

## Build

### Build the spatial tool (cross-platform)

```bash
cmake -S . -B build -DENGINE_BUILD_SPATIAL_DEMO=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Build the Windows game client

Open the **MSYS2 MinGW64** terminal from the project root:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DENGINE_BUILD_GAME=ON
cmake --build build --parallel
```

The build downloads Dear ImGui v1.91.9b and compiles its SDL3/OpenGL backends. The post-build step copies SDL3.dll and runtime assets next to the executable.

The game build is intentionally opt-in: a machine without the matching Windows toolchain should still be able to build and test the platform-independent components.

## Run the development server

From the repository root:

```bash
python -m server.server
```

Optional bind and port configuration:

```bash
python -m server.server --host 127.0.0.1 --tcp-port 4444 --udp-port 4445 --verbose
```

Press `Ctrl+C` for graceful shutdown.

The default bind address is loopback (`127.0.0.1`). Use `0.0.0.0` only on a trusted development network and configure the host firewall appropriately.

## Run tests

```bash
python -m unittest discover -s tests/python -v
```

The tests cover packet framing, fragmented TCP reads, legacy C++ login payload parsing, JSON login payload parsing, malformed UDP position packets, non-finite coordinates and multiple simultaneous TCP clients.

C++ smoke test:

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Network protocol

See [docs/NETWORK_PROTOCOL.md](docs/NETWORK_PROTOCOL.md).

- TCP: little-endian 32-bit payload length followed by a login payload.
- Legacy C++ login payload: `uint32 username_length`, UTF-8 username, `uint32 password_length`, UTF-8 password.
- JSON login payload is also accepted by the server.
- UDP: exactly 12 bytes: little-endian `uint32 player_id`, `float32 x`, `float32 y`.

The server validates packet sizes and finite coordinates. TCP framing handles fragmented reads. The current C++ client networking implementation is still a prototype: it does not yet implement a full authentication response/state machine, reconnect strategy, encryption, or production-grade timeout policy.

## Security notes

- The server's default authentication callback is a development placeholder that accepts non-empty credentials.
- Passwords are not logged, but the transport is not encrypted.
- Do not expose this server to the public internet.
- Do not reuse real passwords in local testing.
- A production server needs TLS, real identity verification, rate limiting, session management, input validation, abuse controls and authoritative server-side simulation.

## Known limitations

- Game client networking currently targets Windows/Winsock.
- Client/server authentication is not a complete production login system.
- UDP movement packets are not yet authenticated, sequenced, rate-limited or reconciled.
- Physics/collision, audio, entity replication and dedicated server simulation are not implemented as complete engine subsystems.
- The rendering path uses legacy OpenGL immediate-mode drawing; a modern renderer would use batched geometry and shaders.
- Automated game-window/rendering tests require a graphics-capable runtime and are not claimed by the current CI suite.

## Development workflow

1. Create a feature branch.
2. Make one focused change at a time.
3. Run Python tests and CMake/CTest before pushing.
4. Keep generated build output out of Git.
5. Update protocol or architecture docs when behavior changes.

## License

No project-level license was included in the supplied source archive. Add a license before accepting external contributions or distributing the project.

# Architecture overview

## Runtime layers

- **Game application (`game/src`)** owns the application loop and selects game states.
- **Engine public interfaces (`engine/include/engine`)** define shared game types and subsystem APIs.
- **Engine implementation (`engine/src`)** contains animation, assets, core update, networking, rendering/UI and world/player behavior.
- **Development server (`server`)** is a separate Python process. It is not currently an authoritative simulation server.
- **Spatial grid (`engine/spatial/spatial_grid.hpp`)** is a reusable header-only broad-phase partitioning primitive. The current game world does not yet use it for collision or rendering culling.

## Ownership and lifecycle

The application creates the renderer and game context. GPU textures must be released while the OpenGL context is still alive; therefore the application unloads assets before shutting down the renderer. Renderer initialization tracks SDL, OpenGL and ImGui resources so partial initialization can be unwound safely.

## Build boundaries

The current client networking implementation uses WinSock and the bundled SDL3 import library is a MinGW import library. Consequently, the desktop client target is currently enabled only on Windows. The spatial-grid tests and Python server tests are platform-independent.

## Next architectural steps

1. Extract networking into a platform-independent transport interface and implement Windows/POSIX backends.
2. Introduce a versioned protocol with explicit message types and server responses.
3. Move player/world state into a simulation layer independent of rendering.
4. Add integration tests that launch a server and connect multiple clients.
5. Add deterministic physics/collision tests before integrating spatial partitioning into gameplay.

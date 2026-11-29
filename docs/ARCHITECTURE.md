# Architecture notes

## Current runtime

- `game/main.cpp` owns the application loop and top-level game state transitions.
- `Renderer` owns SDL3, OpenGL and Dear ImGui lifecycle and drawing.
- `AssetManager` loads JSON configuration and GPU textures.
- `MainPlayer`, `Animator` and `Camera` implement local player movement, sprite animation and camera following.
- `NetworkManager` contains the Windows TCP/UDP client transport.
- `server/server.py` is a Python development listener and packet validator.
- `engine/include/engine/spatial` contains the reusable spatial partitioning prototype.

## Boundaries and next engineering steps

1. Extract renderer, platform, assets, gameplay and networking into independent libraries.
2. Replace raw `void*` SDL/OpenGL handles with RAII wrappers and deterministic teardown.
3. Introduce a typed packet codec shared by client and server test fixtures.
4. Move socket ownership to RAII and add reconnect, deadlines and explicit connection states.
5. Add an authoritative server simulation before calling this a multiplayer game engine.
6. Replace immediate-mode OpenGL with a batched renderer.
7. Add deterministic unit tests for animation, camera transforms, asset parsing and movement.

The present structure is a transitional improvement, not a claim that every subsystem has already been fully modularized.

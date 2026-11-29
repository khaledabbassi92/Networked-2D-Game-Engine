#include <engine/core.hpp>
#include <iostream>
#include <SDL3/SDL.h>

int main(int argc, char* argv[])
{
    Renderer renderer;
    GameContext game;

    if (!renderer.init(1280, 720, "2D MMO Engine"))
    {
        std::cerr << "[Fatal Error] Failed to initialize rendering context." << std::endl;
        return -1;
    }

    // 1. Load static world assets & textures
    if (game.assets.loadWorldStaticAssets("config/worldstaticassets.json", game.worldStaticAssets))
    {
        game.assets.loadWorldTextures(game.worldStaticAssets);
    }

    // 2. Load animations configuration
    if (game.assets.loadAnimations("config/animations.json"))
    {
        // Bind player walk animation
        game.mainPlayer.animator.play(game.assets.getAnimation("walk"));
        game.mainPlayer.animator.pause(); // Start idle until player moves
        std::cout << "[Engine] Initialized player animator with 'walk' clip.\n";
    }
    else
    {
        std::cerr << "[Engine Warning] Could not load animations.json; check path and syntax.\n";
    }

    while (renderer.isRunning())
    {
        float deltaTime = renderer.getDeltaTime();

        // Pump events so keyboard state updates correctly
        SDL_PumpEvents();

        // 1. STATE MACHINE & LOGIC UPDATE
        switch (game.state)
        {
            case GameState::Login:
            {
                if (game.ui.isConnectPressed())
                {
                    const bool connected = game.net.connectTCP() && game.net.connectUDP();
                    if (connected && game.net.sendLoginRequest(game.ui))
                    {
                        game.world.spawnWorld(game.state);
                    }
                    else
                    {
                        std::cerr << "[Network] Could not connect or send login request. Start the server and try again.\n";
                        game.net.shutdown();
                    }
                }
                break;
            }
            case GameState::Playing:
            {
                const bool* keyState = SDL_GetKeyboardState(NULL);
                if (keyState && keyState[SDL_SCANCODE_ESCAPE])
                {
                    game.world.despawnWorld(game.state);
                    game.net.shutdown();
                }
                else
                {
                    game.update(deltaTime);
                }
                break;
            }
            case GameState::Options:
            {
                break;
            }
        }

        // 2. RENDERING PASS
        renderer.beginFrame(game.camera);

        switch (game.state)
        {
            case GameState::Login:
            {
                renderer.drawLoginWindow(game.ui);
                break;
            }
            case GameState::Playing:
            {
                if (game.world.world_isSpawned)
                {
                    renderer.renderScene(game.worldStaticAssets, game.mainPlayer, game.camera);
                }
                renderer.drawHUD(game.mainPlayer, game.camera, game.worldStaticAssets);
                break;
            }
            case GameState::Options:
            {
                break;
            }
        }

        renderer.endFrame();
    }

    game.assets.unloadAll();
    game.net.shutdown();
    renderer.shutdown();

    return 0;
}

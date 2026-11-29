#include <engine/core.hpp>

void GameContext::update(float deltaTime)
{
    if (state == GameState::Playing)
    {
        mainPlayer.update(deltaTime);
        net.sendPlayerPosition(mainPlayer, deltaTime);
        camera.follow(mainPlayer, deltaTime);
    }
}
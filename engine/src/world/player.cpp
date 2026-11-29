#include <engine/core.hpp>
#include <SDL3/SDL.h>

void MainPlayer::update(float deltaTime)
{
    if (!isAlive) return;

    const bool* keys = SDL_GetKeyboardState(nullptr);
    float speed = 250.0f * deltaTime;

    bool movingX = false;
    bool movingY = false;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) {
        position.y -= speed;
        movingY = true;
    }
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) {
        position.y += speed;
        movingY = true;
    }
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) {
        position.x -= speed;
        movingX = true;
        flipX = true; // Face Left
    }
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) {
        position.x += speed;
        movingX = true;
        flipX = false; // Face Right
    }

    isMoving = (movingX || movingY);

    // If moving, resume playback; if stopped, pause on resting stance frame
    if (isMoving) {
        animator.resume();
        animState = PlayerAnimState::Walk;
    } else {
        animator.pause();
        animator.currentFrame = animator.currentAnim.startFrame; // Stance frame
        animState = PlayerAnimState::Idle;
    }

    // Advance animator clock
    animator.update(deltaTime);
}

void MainPlayer::setAnimState(PlayerAnimState newState, const AssetManager& assets) {
    animState = newState;
    if (newState == PlayerAnimState::Walk) {
        animator.play(assets.getAnimation("walk"));
    } else {
        if (assets.hasAnimation("idle")) {
            animator.play(assets.getAnimation("idle"));
        } else {
            animator.pause();
            animator.currentFrame = animator.currentAnim.startFrame;
        }
    }
}

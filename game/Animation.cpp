#include "core.h"

void Animation::setAnimation(int start, int end, int cols, int rows, float duration, bool loop) {
    startFrame = start;
    endFrame = end;
    sheetColumns = cols;
    sheetRows = rows;
    frameDuration = duration;
    looping = loop;
}

void Animator::update(float deltaTime) {
    if (!isPlaying) return;
    currentTime += deltaTime;
    if (currentTime >= currentAnim.frameDuration) {
        currentTime = 0.0f;
        currentFrame++;
        if (currentFrame > currentAnim.endFrame) {
            if (currentAnim.looping) {
                currentFrame = currentAnim.startFrame;
            } else {
                currentFrame = currentAnim.endFrame;
                isPlaying = false;
            }
        }
    }
}

void Animator::play(const Animation& anim) {
    currentAnim = anim;
    currentFrame = anim.startFrame;
    currentTime = 0.0f;
    isPlaying = true;
}
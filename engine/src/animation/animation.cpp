#include <engine/core.hpp>

void Animation::setAnimation(int start, int end, int cols, int rows, float duration, bool loop) {
    startFrame = start;
    endFrame = end;
    sheetColumns = cols > 0 ? cols : 1;
    sheetRows = rows > 0 ? rows : 1;
    frameDuration = duration > 0.001f ? duration : 0.1f;
    looping = loop;
}

void Animator::update(float deltaTime) {
    if (!isPlaying) return;
    if (currentAnim.frameDuration <= 0.0001f) return;

    currentTime += deltaTime * playbackSpeed;

    // Sub-frame delta accumulation loop ensures smooth animation without dropped time
    while (currentTime >= currentAnim.frameDuration) {
        currentTime -= currentAnim.frameDuration;
        currentFrame++;

        if (currentFrame > currentAnim.endFrame) {
            if (currentAnim.looping) {
                currentFrame = currentAnim.startFrame;
            } else {
                currentFrame = currentAnim.endFrame;
                isPlaying = false;
                break;
            }
        }
    }
}

void Animator::play(const Animation& anim) {
    if (currentAnim.textureId == anim.textureId &&
        currentAnim.startFrame == anim.startFrame &&
        currentAnim.endFrame == anim.endFrame &&
        isPlaying) {
        return;
    }

    currentAnim = anim;
    currentFrame = anim.startFrame;
    currentTime = 0.0f;
    isPlaying = true;
}

void Animator::reset() {
    currentFrame = currentAnim.startFrame;
    currentTime = 0.0f;
    isPlaying = true;
}

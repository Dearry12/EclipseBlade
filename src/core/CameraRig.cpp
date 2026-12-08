#include "CameraRig.hpp"
#include "Config.hpp"
#include <algorithm>
#include <cmath>

void CameraRig::Init(Vector2 startTarget) {
    smoothTarget = startTarget;
    camera.target = startTarget;
    camera.offset = {Config::SCREEN_WIDTH * 0.5f, Config::SCREEN_HEIGHT * 0.55f};
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;
}

void CameraRig::AddTrauma(float amount) {
    trauma = std::min(1.0f, trauma + amount);
}

void CameraRig::Update(float dt, Vector2 playerCenter, int facing, float levelWidthPx, float levelHeightPx) {
    Vector2 desired{
        playerCenter.x + facing * 85.0f,
        playerCenter.y - 25.0f
    };

    float halfW = Config::SCREEN_WIDTH * 0.5f;
    float halfH = Config::SCREEN_HEIGHT * 0.5f;
    if (levelWidthPx > Config::SCREEN_WIDTH) {
        desired.x = std::clamp(desired.x, halfW, levelWidthPx - halfW);
    }
    if (levelHeightPx > Config::SCREEN_HEIGHT) {
        desired.y = std::clamp(desired.y, halfH * 0.85f, levelHeightPx - halfH * 0.75f);
    }

    float lerpFactor = 1.0f - std::exp(-8.5f * dt);
    smoothTarget.x += (desired.x - smoothTarget.x) * lerpFactor;
    smoothTarget.y += (desired.y - smoothTarget.y) * lerpFactor;

    trauma = std::max(0.0f, trauma - dt * 2.2f);
    float shake = trauma * trauma * 14.0f;
    float offsetX = (GetRandomValue(-100, 100) / 100.0f) * shake;
    float offsetY = (GetRandomValue(-100, 100) / 100.0f) * shake;

    camera.target = {smoothTarget.x + offsetX, smoothTarget.y + offsetY};
}
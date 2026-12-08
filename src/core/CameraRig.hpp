#pragma once
#include "raylib.h"

class CameraRig {
public:
    Camera2D camera{};

    void Init(Vector2 startTarget);
    void Update(float dt, Vector2 playerCenter, int facing, float levelWidthPx, float levelHeightPx);
    void AddTrauma(float amount);

private:
    Vector2 smoothTarget{0.0f, 0.0f};
    float trauma = 0.0f;
};
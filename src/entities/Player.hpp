#pragma once
#include "raylib.h"
#include "../physics/LevelMap.hpp"
#include <vector>

struct Afterimage {
    Rectangle rect;
    float alpha;
};

class Player {
public:
    Rectangle hitbox{120.0f, 500.0f, 26.0f, 38.0f};
    Vector2 velocity{0.0f, 0.0f};
    int facing = 1; // 1 = Right, -1 = Left

    int maxHP = 100;
    int currentHP = 100;

    void Reset(Vector2 spawnPos);
    void Update(float dt, const LevelMap& map);
    void Draw() const;

    Vector2 Center() const {
        return {hitbox.x + hitbox.width * 0.5f, hitbox.y + hitbox.height * 0.5f};
    }

private:
    bool isGrounded = false;
    bool onWallLeft = false;
    bool onWallRight = false;
    bool canDoubleJump = true;
    bool canAirDash = true;

    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    float wallJumpLockTimer = 0.0f;

    bool isDashing = false;
    float dashTimer = 0.0f;
    float dashCooldownTimer = 0.0f;
    float afterimageSpawnTimer = 0.0f;

    std::vector<Afterimage> afterimages;
};